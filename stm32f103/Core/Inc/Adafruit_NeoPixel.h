
#ifndef _ADAFRUIT_NEOPIXEL_H_
#define _ADAFRUIT_NEOPIXEL_H_

#include "stm32f1xx_hal.h"
#include "spi.h"

/* ---- 灯珠数量: 只改这里, 整个工程都跟着变 ---- */
#ifndef PIXEL_NUM
#define PIXEL_NUM           22
#endif

/* 把所有灯珠设成黑色(只清缓冲区, 不发送) —— 共用灯效核心 ws2812_fx.c 需要 */
void ws2812_clear(void);

/************************************************************************************************************************************/

void Send_8bits(uint8_t dat); // 声明发送 8 位数据的函数，用于向 WS2812B LED 灯发送单个字节的数据

void Send_2811_24bits(uint8_t GData, uint8_t RData, uint8_t BData); // 声明发送 WS2811 24 位数据的函数，按照 G-R-B 的顺序发送 24 位数据来控制一个 LED 灯的颜色

void setAllPixelColor(uint8_t r, uint8_t g, uint8_t b); // 声明设置所有像素颜色的函数，将所有 LED 灯设置为相同的 RGB 颜色

void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b); // 声明设置指定像素颜色的函数，通过像素编号设置对应 LED 灯的 RGB 颜色

void SetPixelColor(uint16_t n, uint32_t c); // 声明通过 32 位颜色值设置指定像素颜色的函数，将 32 位颜色值分解为 RGB 分量来设置 LED 灯颜色

void PixelUpdate(void); // 声明像素更新函数，用于发送数据后刷新 LED 灯显示，确保数据被正确应用到 LED 灯上

uint32_t Wheel(uint8_t WheelPos); // 声明根据色相轮位置生成颜色的函数，用于生成彩虹等渐变颜色效果

void rainbow(uint8_t wait); // 声明生成彩虹效果的函数，使 LED 灯显示出彩虹般的渐变颜色变化

void rainbowCycle(uint8_t wait); // 声明循环彩虹效果的函数，让彩虹效果在 LED 灯上循环移动

void theaterChase(uint32_t c, uint8_t wait); // 声明剧院追逐灯光效果的函数，模拟剧院灯光追逐的效果

void theaterChaseRainbow(uint8_t wait); // 声明带有彩虹效果的剧院追逐灯光效果函数，结合彩虹颜色和追逐效果

void colorWipe(uint32_t c, uint8_t wait); // 声明颜色填充效果的函数，逐个点亮 LED 灯形成颜色填充的效果

/************************************************************************************************************************************/

void WS2812B_Init(void); // 声明 WS2812B 初始化函数，对 WS2812B LED 灯进行初始化设置

void WS2812B_Test(void); // 声明 WS2812B 测试函数，用于测试 WS2812B LED 灯是否正常工作

void ws2812_RGB_set(uint8_t R, uint8_t G, uint8_t B, uint8_t led_id); // 声明设置 WS2812B RGB 值的函数，直接设置指定 LED 灯的 RGB 颜色值

void pixel_show(void); // 声明显示像素数据的函数，将准备好的像素数据发送到 LED 灯上显示

void flow_led(unsigned char R, unsigned char G, unsigned char B); // 声明流动 LED 效果的函数，使 LED 灯呈现出流动的灯光效果

/************************************************************************************************************************************/

#endif // ADAFRUIT_NEOPIXEL_H
