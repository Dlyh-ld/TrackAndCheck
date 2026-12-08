#include "Motor.h"

extern TIM_HandleTypeDef htim2;


void Motor_Init(void)
{
	//使能STAY引脚
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
	
	//初始化PWM占空比为零
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
	
	//拉低IN1和IN2引脚电平
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
	
	//开启PWM时钟
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
	
}


void Motor_Forward(void)
{
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
}

void Motor_Back(void)
{
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
}

void Motor_Stay(void)
{
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
}


int16_t Motor_SetSpeed(int16_t speed)
{
	int16_t  mag;
	uint16_t duty;

	if(speed > MOTOR_PWM_MAX) speed = MOTOR_PWM_MAX;
	if(speed < -MOTOR_PWM_MAX) speed = -MOTOR_PWM_MAX;

	mag = (speed >= 0) ? speed : (int16_t)(-speed);   /* 取幅值，死区按绝对值判断 */
	if((speed != 0) && (mag < MOTOR_MIN_START))       /* 0 仍保持 0 */
	{
		mag = MOTOR_MIN_START;
	}

	if(speed > 0)
	{
		Motor_Forward();
	}else if(speed < 0)
	{
		Motor_Back();
	}
	else
	{
		Motor_Stay();
	}

	duty = (uint16_t)mag;                             /* 一定是正数，不会超过 ARR */
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, duty);

	return speed;
}
	
void Motor_Stop(void)
{
	Motor_SetSpeed(0);
}

void Motor_Brake(void)
{
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
}
	









