/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  *
  *                   本工程的引脚分配、定时器参数见根目录 PIN_CONFIG_CN.md。
  *                   各功能模块的头文件都在 HARDWARE/ 目录下：
  *                     oled.h      —— OLED 显示（软件 I2C）
  *                     Motor.h     —— 电机 PWM + 方向
  *                     encoder.h   —— TIM3 编码器测速
  *                     ultrasonic.h—— TIM4 超声波测距
  *                     receive.h   —— 串口帧解析
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
/* 头文件保护：防止 main.h 被重复包含 */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"      /* STM32F1 的 HAL 库，所有外设驱动都依赖它 */

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* 用户自己的头文件放在这里。
   注意：放进 main.h 会被所有包含 main.h 的文件间接包含，
   一般建议直接在各 .c 文件里包含自己需要的头文件即可 */
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
/* 用户自定义类型（结构体、枚举、typedef）放这里 */
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
/* 用户自定义常量放这里 */
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */
/* 用户自定义宏放这里（本工程的硬件参数都放在各模块自己的头文件里） */
/* USER CODE END EM */

/* 由 CubeMX 生成的 MSP 后置初始化函数：
   作用是把 PWM 输出脚（PA15）配置成复用推挽，并打开 TIM2 部分重映射。
   它在 MX_TIM2_Init() 末尾被自动调用，用户不需要自己调用。 */
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
/* 全局错误处理函数：HAL 初始化失败（时钟、外设等）时会调用它，
   函数内部是关中断 + 死循环，用来快速定位硬件/配置问题 */
void Error_Handler(void);

/* USER CODE BEGIN EFP */
/* 用户自定义函数原型放这里 */
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/*
 * ===================== 本工程硬件资源速查 =====================
 *   电机 PWM   PA15   TIM2_CH1，1 kHz，占空比 0~1000
 *   电机方向   PB0(IN1) / PB1(IN2)，PB12 为驱动板 STBY（初始高）
 *   编码器     PA6 = TIM3_CH1，PA7 = TIM3_CH2，四倍频
 *   超声波     PB3、PB4 = Trig，PB6、PB7 = Echo（TIM4 输入捕获）
 *   串口       PA9 = TX，PA10 = RX，115200 8N1
 *   OLED       PB10 = SCL，PB11 = SDA（软件 I2C）
 *   按键       PB5，上拉输入，按下为低
 *   调试       PA13/PA14 保留 SWD，PA15/PB3/PB4 已从 JTAG 释放
 * ==============================================================
 */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
