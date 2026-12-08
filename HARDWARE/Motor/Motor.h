#ifndef __MOTOR_H_
#define __MOTOR_H_

#include "main.h"


#define MOTOR_PWM_MAX           500

#define MOTOR_MIN_START         150

void Motor_Init(void);
void Motor_Forward(void);
void Motor_Back(void);
void Motor_Stay(void);
int16_t Motor_SetSpeed(int16_t speed);
void Motor_Stop(void);
void Motor_Brake(void);

#endif


