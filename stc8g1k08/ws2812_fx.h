/*==========================================================================
 *  ws2812_fx.h  --  WS2812B 灯效核心 (STC8 与 STM32 共用同一份)
 *--------------------------------------------------------------------------
 *  设计: 每个灯效只提供**一个"渲染一帧"的函数**:
 *
 *          void fx_xxx(u16 f);     f = 帧序号(从 0 开始)
 *
 *  它只负责往帧缓冲里填颜色, **不发送、不延时**。
 *  发送和延时由各平台的包装层负责:
 *
 *      STC8  : 主循环里 render(f) -> pixel_show() -> delay_ms(wait) -> f++
 *      STM32 : for (f=0; f<frames; f++) { render(f); pixel_show(); HAL_Delay(wait); }
 *
 *  这样一来:
 *    - 35 个灯效**只写一份代码**, 两个平台表现完全一致;
 *    - 加灯效 = 写一个渲染函数 + 在下面的表里加一行, 两个平台同时生效。
 *
 *  需要保存跨帧状态的灯效(twinkle/fire/meteor/sinelon/candle/lightning)统一
 *  使用核心内部的 g_fx_aux[] 数组, 并在 **f == 0 时自己初始化**。
 *  (因为切换灯效时帧号会归零, 所以不需要额外的 init 函数)
 *========================================================================*/

#ifndef __WS2812_FX_H__
#define __WS2812_FX_H__

#include "fx_port.h"

/* 渲染函数指针类型 */
typedef void (*fx_render_t)(u16 f);

/* 灯效表项: 渲染函数 + 总共跑多少帧 + 每帧间隔多少毫秒 */
typedef struct
{
    fx_render_t render;
    u16         frames;
    u8          wait;
} FxEntry;

/* 灯效表(定义在 ws2812_fx.c 里) */
extern const FxEntry FX_ROM g_fx_table[];
extern const u8      FX_ROM g_fx_count;

/*==========================================================================
 *                        灯效参数 (可调)
 *  ★ 这些数值 ws2812_fx.c(渲染) 和 ws2812_fx_tab.c(灯效表) 都要用,
 *    所以放在头文件里。改这里, 两个平台同时生效。
 *========================================================================*/
#define COMET_TAIL          8                       /* 彗星尾巴长度(灯) */
#define COMET_DECAY         ((u8)(256 / COMET_TAIL))
#define COMET_RUNS          8                       /* 彗星跑几趟算一轮 */

#define SCAN_TAIL           10                      /* 扫描尾巴长度 */
#define SCAN_DECAY          24
#define SCAN_ROUNDS         6

#define TWINKLE_DECAY       8                       /* 星光每帧变暗多少 */
#define TWINKLE_NEW         2                       /* 星光每帧新点亮几颗 */

#define METEOR_DECAY        24                      /* 流星尾迹衰减 */
#define STACK_HOLD          10                      /* 堆积填满后停顿帧数 */
#define SPARKLE_NUM         3                       /* 火花的白点个数 */

#define FIRE_COOLING        16                      /* 火焰每帧最多降温(越小火越高) */
#define FIRE_SPARKING       140                     /* 火焰点火概率(0~255) */

#define LIGHTNING_CHANCE    18                      /* 闪电触发概率(0~255) */

#define HUE_STEP            ((u8)(256 / FX_NUM))    /* 相邻灯的色相差 */

/* ---- 各灯效一轮的帧数(渲染函数和灯效表都要用) ---- */
#define FLOW_SWEEP          ((u16)((FX_NUM - 3) * 2))
#define WIPE_LEN            ((u16)(FX_NUM + 1))
#define STACK_PER           ((u16)(FX_NUM + STACK_HOLD + FX_NUM))
#define COMET_PER           ((u16)(FX_NUM + COMET_TAIL))
#define SCAN_PER            ((u16)((FX_NUM - 1) * 2))
#define BREATH_PER          ((u16)64)
#define DCOMET_PER          ((u16)(FX_NUM / 2 + COMET_TAIL))
#define HB_PER              ((u16)40)
#define EXP_PER             ((u16)FX_NUM)
/*==========================================================================
 *  全部灯效的渲染函数
 *  (编号就是表里的顺序, 也是按键切换的顺序)
 *========================================================================*/
void fx_flow(u16 f);                /*  0 三点流水灯(5 色)              */
void fx_gradient(u16 f);            /*  1 整条渐变 红->绿->蓝->红       */
void fx_rainbow_scroll(u16 f);      /*  2 彩虹色盘滚动                  */
void fx_rainbow_cycle(u16 f);       /*  3 彩虹环绕(首尾相接的彩带)      */
void fx_color_wipe(u16 f);          /*  4 颜色填充(7 色)                */
void fx_theater_chase(u16 f);       /*  5 剧院追逐                      */
void fx_theater_rainbow(u16 f);     /*  6 彩虹追逐                      */
void fx_breath(u16 f);              /*  7 呼吸灯                        */
void fx_comet(u16 f);               /*  8 彗星拖尾                      */
void fx_scanner(u16 f);             /*  9 来回扫描 (KITT/Cylon)         */
void fx_twinkle(u16 f);             /* 10 星光闪烁                      */
void fx_alternate(u16 f);           /* 11 奇偶交替                      */
void fx_stacker(u16 f);             /* 12 堆积填满                      */
void fx_rainbow_all(u16 f);         /* 13 整条同步彩虹                  */
void fx_fire(u16 f);                /* 14 火焰                          */
void fx_rainbow_wipe(u16 f);        /* 15 彩虹填充                      */
void fx_double_comet(u16 f);        /* 16 双向彗星(两端向中间)          */
void fx_meteor(u16 f);              /* 17 流星雨                        */
void fx_juggle(u16 f);              /* 18 杂耍(三点绕行)                */
void fx_sinelon(u16 f);             /* 19 正弦奔跑                      */
void fx_confetti(u16 f);            /* 20 五彩纸屑                      */
void fx_sparkle(u16 f);             /* 21 火花(暗底 + 随机白点)         */
void fx_running_lights(u16 f);      /* 22 跑马波浪                      */
void fx_heartbeat(u16 f);           /* 23 心跳                          */
void fx_strobe(u16 f);              /* 24 爆闪                          */
void fx_police(u16 f);              /* 25 警灯                          */
void fx_lightning(u16 f);           /* 26 闪电                          */
void fx_candle(u16 f);              /* 27 蜡烛                          */
void fx_wave(u16 f);                /* 28 波浪                          */
void fx_wipe_reverse(u16 f);        /* 29 反向填充                      */
void fx_double_chase(u16 f);        /* 30 双向追逐                      */
void fx_checker(u16 f);             /* 31 棋盘交替                      */
void fx_expand(u16 f);              /* 32 向两端展开再收回              */
void fx_random_jump(u16 f);         /* 33 整条随机跳色                  */
void fx_pride(u16 f);               /* 34 彩虹长带滚动                  */

#endif /* __WS2812_FX_H__ */
