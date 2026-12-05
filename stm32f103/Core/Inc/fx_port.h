/*==========================================================================
 *  fx_port.h  --  STM32 (HAL) 平台的适配层 (共用灯效核心 ws2812_fx.c 用)
 *--------------------------------------------------------------------------
 *  ws2812_fx.c / ws2812_fx.h / ws2812_fx_tab.c 是 STM32 和 STC8 两个工程
 *  **共用同一份文件**。两边平台的差异全部集中在本文件里, 核心代码里
 *  不出现任何平台相关的东西。
 *
 *  核心代码只依赖下面 4 样东西:
 *      FX_NUM                     灯珠数量
 *      ws2812_RGB_set(R,G,B,id)   往帧缓冲写一个灯的颜色
 *      ws2812_clear()             整条清黑(只清缓冲, 不发送)
 *      fx_wheel(pos, &r,&g,&b)    色相轮
 *========================================================================*/

#ifndef __FX_PORT_H__
#define __FX_PORT_H__

#include "Adafruit_NeoPixel.h"      /* 提供 PIXEL_NUM / ws2812_RGB_set / Wheel */

typedef uint8_t  u8;
typedef uint16_t u16;

/* ---- 灯珠数量 ---- */
#define FX_NUM      PIXEL_NUM

/* ---- MDK 里常量天生就是只读的, 不需要 code 段关键字 ---- */
#define FX_ROM
#define FX_RAM

/* ---- 色相轮 ----
 * STM32 版 Wheel() 返回 32 位颜色值(0xRRGGBB), 这里统一成"输出三个字节",
 * 这样核心代码就能和 STC 版共用同一份。 */
#define fx_wheel(p, pr, pg, pb)                     \
    do {                                            \
        uint32_t _c = Wheel(p);                     \
        *(pr) = (u8)(_c >> 16);                     \
        *(pg) = (u8)(_c >> 8);                      \
        *(pb) = (u8)_c;                             \
    } while (0)

#endif /* __FX_PORT_H__ */
