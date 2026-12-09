#ifndef __ULTRASONIC_H
#define __ULTRASONIC_H

#include "main.h"
#include <stdint.h>

/*  Trig1 PB3   Echo1 PB6 -> TIM4_CH1
 *  Trig2 PB4   Echo2 PB7 -> TIM4_CH2
 *  TIM4: PSC = 711，每计数 10us；距离 cm = 计数 x 10 / 58          */
#define ULTRA_NUM       2
#define ULTRA_NEAR_CM   10U

void     Ultrasonic_Init(void);
void     Ultrasonic_Trigger(uint8_t id);
void     Ultrasonic_Reset(uint8_t id);
uint8_t  Ultrasonic_PollCm(uint8_t id, uint16_t *cm);
uint8_t  Ultrasonic_MeasureCm(uint8_t id, uint32_t timeout_ms, uint16_t *cm);
uint8_t  Ultrasonic_IsNear(uint8_t id);
uint8_t  Ultrasonic_IsNearAny(void);

#endif
