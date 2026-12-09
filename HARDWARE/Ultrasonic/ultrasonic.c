#include "ultrasonic.h"

extern TIM_HandleTypeDef htim4;

static const uint16_t s_trig[ULTRA_NUM] = { GPIO_PIN_3, GPIO_PIN_4 };
static const uint32_t s_ic[ULTRA_NUM]   = { TIM_CHANNEL_1, TIM_CHANNEL_2 };

typedef struct
{
    uint32_t rise;
    uint16_t width;                 /* TIM4 计数（10us） */
    uint16_t cm;                    /* 最近一次距离 */
    volatile uint8_t phase;         /* 0 等上升沿，1 等下降沿 */
    volatile uint8_t ready;
    volatile uint8_t near;          /* 1 = 最近一次 <= 10cm */
} UltraCh_t;

static UltraCh_t s_ch[ULTRA_NUM];

/* 粗略微秒延时：72MHz 下大约 16 次循环 / us */
static void Ultra_DelayUs(uint32_t us)
{
    volatile uint32_t n = us * 16U;

    while (n--)
    {
    }
}

void Ultrasonic_Init(void)
{
    uint8_t i;

    for (i = 0; i < ULTRA_NUM; i++)
    {
        s_ch[i].phase = 0;
        s_ch[i].ready = 0;
        s_ch[i].near  = 0;
        HAL_GPIO_WritePin(GPIOB, s_trig[i], GPIO_PIN_RESET);
    }

    (void)HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_1);
    (void)HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_2);
}

void Ultrasonic_Trigger(uint8_t id)
{
    if (id >= ULTRA_NUM)
    {
        return;
    }

    HAL_GPIO_WritePin(GPIOB, s_trig[id], GPIO_PIN_SET);
    Ultra_DelayUs(15);                       /* HC-SR04 要求 >=10us */
    HAL_GPIO_WritePin(GPIOB, s_trig[id], GPIO_PIN_RESET);
}

void Ultrasonic_Reset(uint8_t id)
{
    if (id >= ULTRA_NUM)
    {
        return;
    }

    s_ch[id].phase = 0;
    s_ch[id].ready = 0;
    s_ch[id].near  = 0;
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim4, s_ic[id], TIM_ICPOLARITY_RISING);
}

/* TIM4 中断 -> HAL_TIM_IRQHandler -> 这里 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint8_t  id;
    uint32_t cap;

    if (htim->Instance != TIM4)
    {
        return;
    }

    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        id = 0;
    }
    else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
    {
        id = 1;
    }
    else
    {
        return;
    }

    if (s_ch[id].phase == 0)                            /* 上升沿：记起点 */
    {
        s_ch[id].rise  = HAL_TIM_ReadCapturedValue(htim, s_ic[id]);
        s_ch[id].phase = 1;
        __HAL_TIM_SET_CAPTUREPOLARITY(htim, s_ic[id], TIM_ICPOLARITY_FALLING);
    }
    else                                                /* 下降沿：算脉宽 */
    {
        cap = HAL_TIM_ReadCapturedValue(htim, s_ic[id]);
        s_ch[id].width = (uint16_t)(cap - s_ch[id].rise);
        s_ch[id].phase = 0;
        s_ch[id].ready = 1;
        __HAL_TIM_SET_CAPTUREPOLARITY(htim, s_ic[id], TIM_ICPOLARITY_RISING);
    }
}

uint8_t Ultrasonic_PollCm(uint8_t id, uint16_t *cm)
{
    if ((id >= ULTRA_NUM) || (s_ch[id].ready == 0))
    {
        return 0;
    }

    s_ch[id].ready = 0;
    s_ch[id].cm    = (uint16_t)(((uint32_t)s_ch[id].width * 10U) / 58U);
    s_ch[id].near  = (s_ch[id].cm <= ULTRA_NEAR_CM) ? 1U : 0U;

    if (cm != 0)
    {
        *cm = s_ch[id].cm;
    }
    return 1;
}

uint8_t Ultrasonic_MeasureCm(uint8_t id, uint32_t timeout_ms, uint16_t *cm)
{
    uint32_t t0;

    if (id >= ULTRA_NUM)
    {
        return 0;
    }

    s_ch[id].ready = 0;
    Ultrasonic_Trigger(id);

    t0 = HAL_GetTick();
    while ((s_ch[id].ready == 0) && ((HAL_GetTick() - t0) < timeout_ms))
    {
    }

    if (s_ch[id].ready)
    {
        return Ultrasonic_PollCm(id, cm);
    }

    Ultrasonic_Reset(id);          /* 没回波：复位状态，否则下一帧会算错 */
    return 0;
}

uint8_t Ultrasonic_IsNear(uint8_t id)
{
    if (id >= ULTRA_NUM)
    {
        return 0;
    }
    return s_ch[id].near;
}

uint8_t Ultrasonic_IsNearAny(void)
{
    return (uint8_t)(s_ch[0].near || s_ch[1].near);
}
