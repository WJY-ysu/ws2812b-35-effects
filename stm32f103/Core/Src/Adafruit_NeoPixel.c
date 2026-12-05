#include "Adafruit_NeoPixel.h"

/*********************** 宏定义 ***********************/

#define PIXEL_MAX            79          // 最大像素数量（单次可控制的 LED 灯数量）
/* PIXEL_NUM 现在统一在 Adafruit_NeoPixel.h 里定义 */
#define PULSE_1_CODE         0x7c       // 代表逻辑 1 的 SPI 脉冲代码
#define PULSE_0_CODE         0x70       // 代表逻辑 0 的 SPI 脉冲代码
#define LED_FLOW_TIME        (50)       // LED 流动效果的时间间隔

/*****************************************************/

// DMA 缓冲区，用于存储要发送到 LED 灯的数据
uint8_t dma_buff[PIXEL_NUM * 24 + 48] = {0};

/// 发送 8 位数据到 SPI 总线
/// @param dat 要发送的 8 位数据
void Send_8bits(uint8_t dat)
{
    uint8_t i = 0;
    uint8_t CodeOne = 0x7c;   // 逻辑 1 的代码
    uint8_t CodeZero = 0x70;  // 逻辑 0 的代码
    
    for(i = 0; i < 8; i++)
    {
        if((dat & 0x80) == 0x80) // 当前位为 1
        {
            HAL_SPI_Transmit_DMA(&hspi1, &CodeOne, 1);
        }
        else // 当前位为 0
        {
            HAL_SPI_Transmit_DMA(&hspi1, &CodeZero, 1);
        }
        dat = dat << 1; // 左移处理下一位
    }
}

/// 发送 WS2811 格式的 24 位数据（G-R-B 顺序）
/// @param GData 绿色数据
/// @param RData 红色数据
/// @param BData 蓝色数据
void Send_2811_24bits(uint8_t GData, uint8_t RData, uint8_t BData)
{
    Send_8bits(GData);  // 发送绿色数据
    Send_8bits(RData);  // 发送红色数据
    Send_8bits(BData);  // 发送蓝色数据
}

/// RGB 缓冲区，用于存储每个像素的 RGB 值
uint8_t rBuffer[PIXEL_MAX] = {0};
uint8_t gBuffer[PIXEL_MAX] = {0};
uint8_t bBuffer[PIXEL_MAX] = {0};

/// 设置所有像素的颜色
/// @param r 红色分量
/// @param g 绿色分量
/// @param b 蓝色分量
void setAllPixelColor(uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t i = 0;
    
    for(i = 0; i < PIXEL_MAX; i++)
    {
        rBuffer[i] = r;  // 设置红色缓冲区
        gBuffer[i] = g;  // 设置绿色缓冲区
        bBuffer[i] = b;  // 设置蓝色缓冲区
    }
    for(i = 0; i < PIXEL_MAX; i++)
    {
        Send_2811_24bits(rBuffer[i], gBuffer[i], bBuffer[i]); // 发送每个像素的颜色数据
    }
    PixelUpdate(); // 更新像素显示
}

/// 设置指定像素的颜色
/// @param n 像素编号
/// @param r 红色分量
/// @param g 绿色分量
/// @param b 蓝色分量
void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t i = 0;
    
    for(i = 0; i < PIXEL_MAX; i++)
    {
        rBuffer[i] = 0;  // 清空红色缓冲区
        gBuffer[i] = 0;  // 清空绿色缓冲区
        bBuffer[i] = 0;  // 清空蓝色缓冲区
    }
    rBuffer[n] = r; // 设置指定像素的红色值
    gBuffer[n] = g; // 设置指定像素的绿色值
    bBuffer[n] = b; // 设置指定像素的蓝色值
    
    for(i = 0; i < PIXEL_MAX; i++)
    {
        Send_2811_24bits(rBuffer[i], gBuffer[i], bBuffer[i]); // 发送每个像素的颜色数据
    }
    PixelUpdate(); // 更新像素显示
}

/// 通过 32 位颜色值设置指定像素的颜色
/// @param n 像素编号
/// @param c 32 位颜色值
void SetPixelColor(uint16_t n, uint32_t c)
{
    uint8_t i = 0;
    rBuffer[n] = (uint8_t)(c >> 16);  // 提取红色分量
    gBuffer[n] = (uint8_t)(c >> 8);   // 提取绿色分量
    bBuffer[n] = (uint8_t)c;          // 提取蓝色分量
    
    for(i = 0; i < PIXEL_MAX; i++)
    {
        Send_2811_24bits(rBuffer[i], gBuffer[i], bBuffer[i]); // 发送每个像素的颜色数据
    }
    PixelUpdate(); // 更新像素显示
}

/// 更新像素显示，发送复位信号
void PixelUpdate(void)
{
    uint8_t rst[30] = {0};                  // 复位信号数据
    HAL_SPI_Transmit_DMA(&hspi1, rst, 30);  // 发送复位信号
}

/// 生成颜色值
/// @param r 红色分量
/// @param g 绿色分量
/// @param b 蓝色分量
/// @return 32 位颜色值
uint32_t Color(uint8_t r, uint8_t g, uint8_t b)
{
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b; // 组合 RGB 分量为 32 位颜色值
}

/// 根据色相轮位置生成颜色
/// @param WheelPos 色相轮位置（0-255）
/// @return 32 位颜色值
uint32_t Wheel(uint8_t WheelPos)
{
    WheelPos = 255 - WheelPos; // 调整色相轮位置
    
    if (WheelPos < 85) // 红 - 绿过渡区域
    {
        return Color(255 - WheelPos * 3, 0, WheelPos * 3);
    }
    if(WheelPos < 170) // 绿 - 蓝过渡区域
    {
        WheelPos -= 85;
        return Color(0, WheelPos * 3, 255 - WheelPos * 3);
    }
    WheelPos -= 170; // 蓝 - 红过渡区域
    return Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}

/// 生成彩虹效果
/// @param wait 每次更新的延时（毫秒）
void rainbow(uint8_t wait)
{
    uint16_t i, j;
    
    for(j = 0; j < 256; j++) // 遍历色相轮
    {
        for(i = 0; i < PIXEL_MAX; i++) // 设置每个像素的颜色
        {
            SetPixelColor(i, Wheel((i + j) & 255));
        }
        PixelUpdate();    // 更新像素显示
        HAL_Delay(wait);  // 延时
    }
}

/// 循环生成彩虹效果
/// @param wait 每次更新的延时（毫秒）
void rainbowCycle(uint8_t wait)
{
    uint16_t i, j;
    
    for(j = 0; j < 256 * 5; j++) // 5 个完整循环
    {
        for(i = 0; i < PIXEL_MAX; i++) // 设置每个像素的颜色
        {
            SetPixelColor(i, Wheel(((i * 256 / PIXEL_MAX) + j) & 255));
        }
        PixelUpdate();    // 更新像素显示
        HAL_Delay(wait);  // 延时
    }
}

/// 生成剧院追逐灯光效果
/// @param c 颜色值
/// @param wait 每次更新的延时（毫秒）
void theaterChase(uint32_t c, uint8_t wait)
{
    for(int j = 0; j < 10; j++) // 10 次追逐循环
    {
        for(int q = 0; q < 3; q++)
        {
            for(uint16_t i = 0; i < PIXEL_MAX; i++) // 点亮部分像素
            {
                SetPixelColor(i + q, c);
            }
            PixelUpdate();    // 更新像素显示
            HAL_Delay(wait);  // 延时
            
            for(uint16_t i = 0; i < PIXEL_MAX; i++) // 熄灭部分像素
            {
                SetPixelColor(i + q, 0);
            }
            PixelUpdate(); // 更新像素显示
        }
    }
}

/// 生成带有彩虹效果的剧院追逐灯光
/// @param wait 每次更新的延时（毫秒）
void theaterChaseRainbow(uint8_t wait)
{
    for(int j = 0; j < 256; j++) // 遍历色相轮
    {
        for(int q = 0; q < 3; q++)
        {
            for(uint16_t i = 0; i < PIXEL_MAX; i++) // 点亮部分像素并设置彩虹颜色
            {
                SetPixelColor(i + q, Wheel((i + j) % 255));
            }
            PixelUpdate();    // 更新像素显示
            HAL_Delay(wait);  // 延时
            
            for(uint16_t i = 0; i < PIXEL_MAX; i++) // 熄灭部分像素
            {
                SetPixelColor(i + q, 0);
            }
            PixelUpdate(); // 更新像素显示
        }
    }
}

/// 生成颜色填充效果
/// @param c 颜色值
/// @param wait 每次更新的延时（毫秒）
void colorWipe(uint32_t c, uint8_t wait)
{
    uint16_t i = 0;
    for(i = 0; i < PIXEL_MAX; i++) // 逐个点亮像素
    {
        SetPixelColor(i, c);
        PixelUpdate();       // 更新像素显示
        HAL_Delay(wait);     // 延时
    }
}

/// 初始化 WS2812B LED 灯
void WS2812B_Init(void)
{
    uint8_t ResCode[50] = {0}; // 复位信号数据
    HAL_SPI_Transmit_DMA(&hspi1, ResCode, 50); // 发送复位信号
}

/// 填充像素数据到 DMA 缓冲区
/// @param pixel_value 像素值
/// @param addr 目标缓冲区地址
void ws2812_pixel_data_fill(uint8_t pixel_value, uint8_t *addr)
{
    for(uint8_t i = 0; i < 8; i++)
    {
        addr[i] = (pixel_value << i) & (0x80) ? PULSE_1_CODE : PULSE_0_CODE; // 根据像素值填充数据
    }
}

/// 设置 WS2812B LED 灯的 RGB 值
/// @param R 红色分量
/// @param G 绿色分量
/// @param B 蓝色分量
/// @param led_id LED 灯编号
void ws2812_RGB_set(uint8_t R, uint8_t G, uint8_t B, uint8_t led_id)
{
    if(led_id >= (PIXEL_NUM)) // 检查 LED 编号是否超出范围
        return;
    
    ws2812_pixel_data_fill(G, dma_buff + (led_id * 24));       // 填充绿色数据
    ws2812_pixel_data_fill(R, dma_buff + (led_id * 24 + 8));   // 填充红色数据
    ws2812_pixel_data_fill(B, dma_buff + (led_id * 24 + 16));  // 填充蓝色数据
}

/// 显示像素数据
void pixel_show(void)
{
    HAL_SPI_Transmit_DMA(&hspi1, dma_buff, sizeof(dma_buff)); // 发送 DMA 缓冲区中的数据
}

/// 生成流动 LED 效果
/// @param R 红色分量
/// @param G 绿色分量
/// @param B 蓝色分量
void flow_led(unsigned char R, unsigned char G, unsigned char B)
{
    for(int i = 0; i < PIXEL_NUM - 3; i++) // 正向流动
    {
        if(i > 0)
        {
            ws2812_RGB_set(0, 0, 0, i - 1); // 熄灭前一个像素
        }
        ws2812_RGB_set(R, G, B, i);         // 点亮当前像素
        ws2812_RGB_set(R, G, B, i + 1);     // 点亮下一个像素
        ws2812_RGB_set(R, G, B, i + 2);     // 点亮再下一个像素
        pixel_show();                       // 显示数据
        HAL_Delay(LED_FLOW_TIME);           // 延时
    }
    
    for(int i = 0; i < PIXEL_NUM - 3; i++) // 反向流动
    {
        if(i > 0)
        {
            ws2812_RGB_set(0, 0, 0, (PIXEL_NUM) - i); // 熄灭前一个像素
        }
        ws2812_RGB_set(R, G, B, (PIXEL_NUM - 1) - i);         // 点亮当前像素
        ws2812_RGB_set(R, G, B, (PIXEL_NUM - 1) - (i + 1));  // 点亮下一个像素
        ws2812_RGB_set(R, G, B, (PIXEL_NUM - 1) - (i + 2));  // 点亮再下一个像素
        pixel_show();                                         // 显示数据
        HAL_Delay(LED_FLOW_TIME);                             // 延时
    }
}

/*==========================================================================
 *  共用灯效核心 ws2812_fx.c 需要这个函数: 整条清黑。
 *  直接往 DMA 缓冲区里填"0 码"(PULSE_0_CODE), 比逐灯调 ws2812_RGB_set 快得多。
 *========================================================================*/
void ws2812_clear(void)
{
    uint16_t i;

    for (i = 0; i < (uint16_t)(PIXEL_NUM * 24); i++)
    {
        dma_buff[i] = PULSE_0_CODE;
    }
}
