/*==========================================================================
 *  fx_port.h  --  STC8G1K08 平台的适配层 (共用灯效核心 ws2812_fx.c 用)
 *--------------------------------------------------------------------------
 *  ws2812_fx.c / ws2812_fx.h 是 STC8 和 STM32 两个工程**共用同一份文件**。
 *  两边平台的差异全部集中在本文件里, 核心代码里不出现任何平台相关的东西。
 *
 *  核心代码只依赖下面 4 样东西:
 *      FX_NUM                          灯珠数量
 *      ws2812_RGB_set(R,G,B,id)        往帧缓冲写一个灯的颜色
 *      fx_wheel(pos, &r,&g,&b)         色相轮
 *      pixel_show()                    把帧缓冲发出去(由平台包装层调用, 不是核心调的)
 *========================================================================*/

#ifndef __FX_PORT_H__
#define __FX_PORT_H__

#include <STC8H.H>
#include "ws2812.h"         /* WS2812_LED_NUM / ws2812_RGB_set / Wheel 的原型 */

/* ---- 统一的基本类型(核心代码里只用 u8 / u16) ---- */
typedef unsigned char   u8;
typedef unsigned int    u16;        /* C51: unsigned int 就是 16 位 */

/* ---- 灯珠数量 ---- */
#define FX_NUM          WS2812_LED_NUM

/* ---- 常量表放哪 / 变量放哪 ----
 * STC 上常量必须显式放进 code 段, 否则会白占宝贵的 RAM */
#define FX_ROM          code
#define FX_RAM          idata

/* ---- 色相轮 ----
 * STC 版的 Wheel() 是"输出三个字节"的形式, 直接用 */
#define fx_wheel(p, pr, pg, pb)     Wheel((p), (pr), (pg), (pb))

#endif /* __FX_PORT_H__ */
