#include "ultrasonic.h"

/* 定时器句柄定义在 main.c（本工程没有 tim.c），这里只做外部声明 */
extern TIM_HandleTypeDef htim4;

/* 每一路的 Trig 引脚和对应的 TIM4 捕获通道 */
static const uint16_t s_trig[ULTRA_NUM] = { GPIO_PIN_3, GPIO_PIN_4 };
static const uint32_t s_ic[ULTRA_NUM]   = { TIM_CHANNEL_1, TIM_CHANNEL_2 };

/* 每一路的测量状态 */
typedef struct
{
    uint32_t rise;                  /* 上升沿时刻的计数值 */
    uint16_t width;                 /* 高电平宽度，单位：TIM4 计数（10us） */
    uint16_t cm;                    /* 最近一次算出的距离，0 表示还没测到 */
    volatile uint8_t phase;         /* 0 = 正在等上升沿，1 = 正在等下降沿 */
    volatile uint8_t ready;         /* 1 = 有新结果待取走 */
    volatile uint8_t near;          /* 1 = 最近一次距离 <= ULTRA_NEAR_CM */
} UltraCh_t;

static UltraCh_t s_ch[ULTRA_NUM];

/*
 * 粗略微秒延时。
 * 72MHz 下 while 循环一次大约 4~5 个周期，取 16 次 ≈ 1us，用来产生
 * 15us 的 Trig 脉冲，精度不要求很高（HC-SR04 只要 >=10us 即可）。
 */
static void Ultra_DelayUs(uint32_t us)
{
    volatile uint32_t n = us * 16U;

    while (n--)
    {
    }
}

/*
 * 初始化：清状态 + 把 Trig 拉低 + 启动两路输入捕获中断。
 * 必须在 MX_TIM4_Init() 之后调用，因为 TIM4 的 GPIO 和时基由 CubeMX 配好。
 */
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

    /* 打开通道捕获中断后，TIM4 会一直监听 Echo 的边沿 */
    (void)HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_1);
    (void)HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_2);
}

/*
 * 发一个触发脉冲：Trig 拉高 15us 再拉低。
 * 模块检测到这个上升沿后自己发 8 个 40kHz 脉冲，并把 Echo 拉高。
 */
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

/*
 * 复位某一路的状态。
 * 关键：测量超时（没回波）时，phase 会停在 1（等下降沿），如果不复位，
 * 下一次 Echo 的上升沿就会被当成下降沿，算出一个错误的宽度。
 */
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

/*
 * TIM4 中断 → HAL_TIM_IRQHandler() → 本函数。
 * 这里必须尽量短：只记录时刻、切换极性、置标志，不做计算和显示。
 *
 * 上升沿：记下计数值 rise，然后把该通道极性切成"下降沿"；
 * 下降沿：再读一次计数值，两次相减就是 Echo 高电平持续的计数个数。
 *         16 位计数器回绕时，无符号减法仍然能得到正确差值。
 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint8_t  id;
    uint32_t cap;

    if (htim->Instance != TIM4)
    {
        return;
    }

    /* htim->Channel 由 HAL 填好，表示这次是哪个通道触发的 */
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
        s_ch[id].ready = 1;                             /* 通知上层有新结果 */
        __HAL_TIM_SET_CAPTUREPOLARITY(htim, s_ic[id], TIM_ICPOLARITY_RISING);
    }
}

/*
 * 取结果（非阻塞）：有新数据才返回 1。
 * 换算：计数 × 10us / 58 = 厘米。58 是声波往返的微秒/厘米常数。
 * 同时更新 10cm 标志位。
 */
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

/*
 * 阻塞测量：触发 → 轮询等待结果 → 超时则复位。
 * timeout_ms 取 30 就足够覆盖 4m 量程（约 23ms 往返）。
 */
uint8_t Ultrasonic_MeasureCm(uint8_t id, uint32_t timeout_ms, uint16_t *cm)
{
    uint32_t t0;

    if (id >= ULTRA_NUM)
    {
        return 0;
    }

    s_ch[id].ready = 0;              /* 丢掉旧结果，避免拿到上一次的 */
    Ultrasonic_Trigger(id);

    t0 = HAL_GetTick();
    while ((s_ch[id].ready == 0) && ((HAL_GetTick() - t0) < timeout_ms))
    {
    }

    if (s_ch[id].ready)
    {
        return Ultrasonic_PollCm(id, cm);
    }

    Ultrasonic_Reset(id);            /* 没回波：复位状态，否则下一帧会算错 */
    return 0;
}

/* 单路 10cm 标志：返回最近一次测量的判定结果 */
uint8_t Ultrasonic_IsNear(uint8_t id)
{
    if (id >= ULTRA_NUM)
    {
        return 0;
    }
    return s_ch[id].near;
}

/* 任一路 10cm 标志：主循环里判断障碍物用它最方便 */
uint8_t Ultrasonic_IsNearAny(void)
{
    return (uint8_t)(s_ch[0].near || s_ch[1].near);
}
