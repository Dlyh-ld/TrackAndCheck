#ifndef __ULTRASONIC_H
#define __ULTRASONIC_H

#include "main.h"
#include <stdint.h>

/*
 * ============================ 硬件连接 ============================
 *   超声波 1:  Trig = PB3   (GPIO 推挽输出，空闲为低)
 *              Echo = PB6   (TIM4_CH1 输入捕获)
 *   超声波 2:  Trig = PB4   (GPIO 推挽输出，空闲为低)
 *              Echo = PB7   (TIM4_CH2 输入捕获)
 *
 *   TIM4: PSC = 711, ARR = 65535
 *         → 计数频率 = 72MHz / 712 = 100 kHz，即每个计数 = 10 us
 *   距离(cm) = 高电平计数 × 10(us) / 58
 *
 *   注意：HC-SR04 的 Echo 是 5V 输出，接入 PB6/PB7 前必须分压到 3.3V
 * ==================================================================
 */

#define ULTRA_NUM       2       /* 超声波路数：id = 0 是 1 号，id = 1 是 2 号 */
#define ULTRA_NEAR_CM   10U     /* 小于等于这个距离(cm)就认为"有障碍物" */

/*
 * 使用顺序（必须遵守）：
 *   1. MX_TIM4_Init() 之后调用一次 Ultrasonic_Init()，启动两路捕获中断；
 *   2. 主循环里用 Ultrasonic_MeasureCm() 拿距离，或 Trigger + PollCm 做非阻塞采集；
 *   3. 用 Ultrasonic_IsNear() / Ultrasonic_IsNearAny() 读 10cm 标志位。
 *
 * 两路不要同时触发，会互相串扰，本模块按顺序单路测量。
 */

void     Ultrasonic_Init(void);                 /* 启动 TIM4 两路输入捕获，只调一次 */
void     Ultrasonic_Trigger(uint8_t id);        /* 只发一个 15us 触发脉冲，不等结果 */
void     Ultrasonic_Reset(uint8_t id);          /* 复位该路状态（测量超时后必须调用） */

/* 非阻塞：该路有新结果返回 1 并输出距离(cm)；没有新结果返回 0 */
uint8_t  Ultrasonic_PollCm(uint8_t id, uint16_t *cm);

/* 阻塞版：触发后等待结果，成功返回 1；超过 timeout_ms 没回波返回 0 */
uint8_t  Ultrasonic_MeasureCm(uint8_t id, uint32_t timeout_ms, uint16_t *cm);

/* 10cm 标志位：该路 / 任一路最近一次测量 <= 10cm 时返回 1 */
uint8_t  Ultrasonic_IsNear(uint8_t id);
uint8_t  Ultrasonic_IsNearAny(void);

#endif
