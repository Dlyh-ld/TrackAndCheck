#ifndef __MOTOR_H_
#define __MOTOR_H_

#include "main.h"

/*
 * ============================ 硬件连接 ============================
 *   PWM  : PA15 -> TIM2_CH1，1 kHz（PSC=71, ARR=999）
 *   IN1  : PB0
 *   IN2  : PB1
 *   STBY : PB12（本驱动不管理，CubeMX 已把它初始化为高电平）
 *
 *   方向真值表（TB6612/AT8236 类驱动）：
 *     IN1=1 IN2=0 → 正转
 *     IN1=0 IN2=1 → 反转
 *     IN1=0 IN2=0 → 滑行停止
 *     IN1=1 IN2=1 → 短接刹车
 * ==================================================================
 */

/* 速度上限：PWM 满量程 = ARR + 1 = 1000，
   这里写 500 表示最高只给 50% 占空比；
   想跑满速就改成 1000。 */
#define MOTOR_PWM_MAX           500

/* 最小起振占空比（约 15%）：
   速度非零但比它小时会被抬到这个值，否则电机常常"嗡嗡响但不转" */
#define MOTOR_MIN_START         150

void Motor_Init(void);                          //电机初始化
void Motor_Forward(void);                       //设置为前进模式
void Motor_Back(void);                          //设置为后退模式
void Motor_Stay(void);                          //停止前进
int16_t Motor_SetSpeed(int16_t speed);          //设置速度speed>0前进，speed<0后退（主要运用的函数）
void Motor_Stop(void);                          //速度设为0
void Motor_Brake(void);                         //刹车

/*
先初始化再设置速度
*/

/* 速度取值范围：-MOTOR_PWM_MAX ~ +MOTOR_PWM_MAX
   例：Motor_SetSpeed(400)   → 40% 正转
       Motor_SetSpeed(-400)  → 40% 反转
       Motor_SetSpeed(0)     → 停止（滑行）                        */

#endif

