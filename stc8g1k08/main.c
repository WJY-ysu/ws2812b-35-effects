/*==========================================================================
 *  STC8G1K08  WS2812B 灯效演示            (Keil C51 / 8051 内核)
 *--------------------------------------------------------------------------
 *  35 个灯效, 自动循环; 两个按键可随时切换(立即响应, 不用等当前帧走完)。
 *
 *  本文件只负责三件事:
 *      1) 1ms 时基 + 按键消抖
 *      2) 按 g_fx_table[] 逐帧调用灯效渲染函数, 再 pixel_show() 发出去
 *      3) 处理按键切灯效
 *
 *  **所有灯效本身都在 ws2812_fx.c 里** —— 那个文件与 STM32 工程共用同一份,
 *  所以两个平台的灯效完全一致。加灯效请改 ws2812_fx.c, 不用动本文件。
 *
 *  引脚:
 *      P5.5 -> WS2812 数据线 DIN
 *      P3.2 -> 按键1: 下一个灯效 (按下接地)
 *      P3.3 -> 按键2: 上一个灯效 (按下接地)
 *
 *  !! 系统时钟必须 24MHz !! 请与 STC-ISP 里"用户程序运行时的 IRC 频率"一致。
 *
 *  !! P3.2/P3.3 是 STC8 的烧录保护引脚 !!
 *     STC-ISP 里「下次冷启动时,P3.2/P3.3为0/0才可下载程序」必须保持**不勾选**,
 *     否则以后每次下载都要按住这两个按键再上电。
 *
 *  !! 本程序不使用任何中断 !!
 *     WS2812 对时序极敏感, 中断会把某一位低电平拉长几十微秒导致整帧错乱。
 *     1ms 时基用 Timer0 轮询实现, 按键也在轮询里扫描。
 *========================================================================*/

#include <STC8H.H>
#include "ws2812.h"
#include "ws2812_fx.h"

/*==========================================================================
 *                          可配置项
 *========================================================================*/

/* 系统时钟(Hz): 与 STC-ISP 里的 IRC 设置一致 */
#define MAIN_Fosc           24000000UL

/* ---- 两个按键 (按下接地, 用准双向口的内部弱上拉) --------------------- */
#define BTN_NEXT            P32         /* P3.2: 下一个灯效 */
#define BTN_PREV            P33         /* P3.3: 上一个灯效 */
/* (想对调两个按键, 把上面两行的 P32 / P33 换过来即可) */

/* 按键消抖时间(ms): 电平连续稳定这么久才认账 */
#define BTN_DEBOUNCE_MS     20

/*==========================================================================
 *                  Timer0: 1ms 时基 (轮询方式, 不用中断)
 *========================================================================*/
#define T0_1MS      ((u16)(65536UL - (MAIN_Fosc / 12UL / 1000UL)))

static void timer0_init(void)
{
    AUXR &= (unsigned char)~0x80;                   /* T0x12 = 0 : 传统 12T 分频 */
    TMOD  = (unsigned char)((TMOD & 0xF0) | 0x01);  /* T0 模式1 : 16 位定时器 */
}

static void timer0_wait_1ms(void)
{
    TH0 = (unsigned char)(T0_1MS >> 8);
    TL0 = (unsigned char)(T0_1MS & 0xFF);
    TF0 = 0;
    TR0 = 1;
    while (!TF0);
    TR0 = 0;
}

/*==========================================================================
 *                          按键 (带消抖)
 *  g_btn_state  bit0 = P3.2 稳定电平, bit1 = P3.3 稳定电平 (1 = 按下)
 *  每个按键各自计数: 电平连续稳定 BTN_DEBOUNCE_MS 毫秒才更新状态,
 *  并且只在"稳定按下"那一刻产生一次事件 (按住不会连续触发)。
 *========================================================================*/
static unsigned char g_btn_state;
static unsigned char g_btn_cnt0;
static unsigned char g_btn_cnt1;
static bit           g_evt_next;
static bit           g_evt_prev;

static void buttons_init(void)
{
    /* P3.2 / P3.3 -> 准双向口 (PxM1=0, PxM0=0), 自带内部弱上拉, 按键直接接地即可 */
    P3M1 &= (unsigned char)~(0x04 | 0x08);
    P3M0 &= (unsigned char)~(0x04 | 0x08);
    P3   |= 0x0C;                                   /* 两个脚先写 1, 让内部上拉生效 */
}

static void btn_poll_1ms(void)
{
    unsigned char raw;

    /* ---------------- P3.2 : 下一个灯效 ---------------- */
    raw = (BTN_NEXT == 0) ? 1 : 0;
    if (raw != (unsigned char)(g_btn_state & 0x01))
    {
        if (g_btn_cnt0 < BTN_DEBOUNCE_MS) g_btn_cnt0++;
        if (g_btn_cnt0 >= BTN_DEBOUNCE_MS)
        {
            g_btn_cnt0 = 0;
            if (raw) { g_btn_state |= 0x01; g_evt_next = 1; }   /* 确认按下 */
            else       g_btn_state &= (unsigned char)~0x01;      /* 确认松开 */
        }
    }
    else g_btn_cnt0 = 0;

    /* ---------------- P3.3 : 上一个灯效 ---------------- */
    raw = (BTN_PREV == 0) ? 1 : 0;
    if (raw != (unsigned char)((g_btn_state >> 1) & 0x01))
    {
        if (g_btn_cnt1 < BTN_DEBOUNCE_MS) g_btn_cnt1++;
        if (g_btn_cnt1 >= BTN_DEBOUNCE_MS)
        {
            g_btn_cnt1 = 0;
            if (raw) { g_btn_state |= 0x02; g_evt_prev = 1; }
            else       g_btn_state &= (unsigned char)~0x02;
        }
    }
    else g_btn_cnt1 = 0;
}

/*--------------------------------------------------------------------------
 * 毫秒延时: 每 1ms 扫一次按键。
 * 一旦有按键事件就立刻返回, 这样按下去马上就能切灯效。
 *------------------------------------------------------------------------*/
static void delay_ms(u16 ms)
{
    while (ms--)
    {
        timer0_wait_1ms();
        btn_poll_1ms();
        if (g_evt_next || g_evt_prev) return;
    }
}

/*==========================================================================
 *                          灯效驱动 (查表分派)
 *========================================================================*/
static u8  g_effect;        /* 当前灯效编号 */
static u16 g_frame;         /* 当前灯效跑到第几帧 */

/*--------------------------------------------------------------------------
 * 渲染并输出一帧。
 * 返回 1 表示这个灯效已经跑完自己的一轮(该换下一个了)。
 *------------------------------------------------------------------------*/
static bit fx_advance(u8 e)
{
    g_fx_table[e].render(g_frame);      /* 1) 只往帧缓冲填颜色 */
    pixel_show();                       /* 2) 一次性发给灯带 */
    delay_ms(g_fx_table[e].wait);       /* 3) 等一帧的时间(顺便扫按键) */

    g_frame++;
    if (g_frame >= g_fx_table[e].frames)
    {
        g_frame = 0;
        return 1;
    }
    return 0;
}

/*==========================================================================
 *                              主函数
 *========================================================================*/
void main(void)
{
    EAXSFR();                   /* 使能扩展 SFR 访问 (STC 官方写法) */

    timer0_init();
    buttons_init();
    WS2812B_Init();             /* P5.5 配成强推挽输出 + 发一次复位信号 */

    g_effect = 0;
    g_frame  = 0;

    while (1)
    {
        /* 一个灯效跑完自己的一轮 -> 自动切下一个 (灯效循环变化) */
        if (fx_advance(g_effect))
        {
            if (++g_effect >= g_fx_count) g_effect = 0;
        }

        /* 按键切灯效 */
        if (g_evt_next)
        {
            g_evt_next = 0;
            g_evt_prev = 0;                     /* 两个同时按下时以"下一个"为准 */
            if (++g_effect >= g_fx_count) g_effect = 0;
            g_frame = 0;
        }
        else if (g_evt_prev)
        {
            g_evt_prev = 0;
            if (g_effect == 0) g_effect = g_fx_count;
            g_effect--;
            g_frame = 0;
        }
    }
}
