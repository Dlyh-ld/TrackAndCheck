#include "encoder.h"

extern TIM_HandleTypeDef htim3;

static int16_t  s_last_cnt;   /* 上次读到的 CNT */
static int16_t  s_last_delta;   /* 最近一次 Update 的增量 */
static int32_t  s_total;   /* 累计计数 */
static int32_t  s_acc;   /* 采样窗口内累计 */
static int32_t  s_cps;   /* 计数/秒 */
static uint32_t s_tick;   /* 上次采样时刻 */

void Encoder_Init(void)
{
	s_last_cnt   = 0;
    s_last_delta = 0;
    s_total      = 0;
    s_acc        = 0;
    s_cps        = 0;
    s_tick       = 0;
	
	__HAL_TIM_SET_COUNTER(&htim3, 0);
	s_tick = HAL_GetTick();
	
	(void)HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
}
	
void Encoder_Update(void)
{
	int16_t  now;
	int16_t  delta;
	uint32_t tick;
	uint32_t dt;
	
	now   = (int16_t)__HAL_TIM_GET_COUNTER(&htim3);
	delta = (int16_t)(now - s_last_cnt);
	s_last_cnt   = now;
	s_last_delta = delta;

	s_total += delta;
	s_acc   += delta;
	
	tick = HAL_GetTick();
	dt   = tick - s_tick;
	if(dt >= ENCODER_SAMPLE_MS)
	{
		s_cps  = (int32_t)(((int32_t)s_acc * 1000) / (int32_t)dt);
		s_acc  = 0;
		s_tick = tick;
	}
}

int16_t Encoder_GetDelta(void)
{
	return s_last_delta;
}

int32_t Encoder_GetTotal(void)
{
	int16_t now = (int16_t)__HAL_TIM_GET_COUNTER(&htim3);

	/* 只读不写，随时可调用，不影响计数 */
	return s_total + (int16_t)(now - s_last_cnt);
}

int8_t Encoder_GetDirection(void)
{
	if(s_cps > 0)
	{
		return 1;
	}
	if(s_cps < 0)
	{
		return -1;
	}
	return 0;
}

int32_t Encoder_GetSpeedCps(void)
{
	return s_cps;
}

float Encoder_GetSpeedRpm(void)
{
	return ((float)s_cps * 60.0f) / (float)ENCODER_COUNTS_PER_REV;
}

float Encoder_GetSpeedMmps(float wheel_diameter_mm)
{
	float rpm = Encoder_GetSpeedRpm();

	return (rpm * 3.1415926f * wheel_diameter_mm) / 60.0f;
}

void Encoder_Reset(void)
{
	__HAL_TIM_SET_COUNTER(&htim3, 0);

	s_last_cnt = 0;
	s_last_delta = 0;
	s_total = 0;
	s_acc = 0;
	s_cps = 0;
	s_tick = HAL_GetTick();
}




