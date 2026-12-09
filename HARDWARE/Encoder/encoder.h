#ifndef __ENCODER_H
#define __ENCODER_H


#include "main.h"

/*
 * ============================ 硬件连接 ============================
 *   A 相 : PA6 -> TIM3_CH1
 *   B 相 : PA7 -> TIM3_CH2
 *   TIM3 : 编码器模式 TI12（四倍频），PSC = 0，ARR = 65535，无中断
 *
 *   每转计数 = 编码器线数 × 4（四倍频）× 减速比
 *   距离(mm) = 累计计数 ÷ 每转计数 × π × 轮径(mm)
 * ==================================================================
 */
 
 
 //使用示例
 /*
 
 while (1)
{
    Encoder_Update();                                                     每次循环调一次，微秒级，不阻塞 

    int32_t cnt = Encoder_GetTotal();                                     累计计数，带符号 
    int32_t rpm = (Encoder_GetSpeedCps() * 60) / ENCODER_COUNTS_PER_REV;
    int32_t mmv = mm(cnt);                                                累计走了多少毫米 
    int8_t  dir = Encoder_GetDirection();                                 1 正 / -1 反 / 0 停 

    (void)rpm; (void)mmv; (void)dir;
}
 
*/
 
 
 
 
 

#define ENCODER_PPR             13      /* 编码器单相每转脉冲数 */
#define ENCODER_GEAR_RATIO      20      /* 减速比；直连电机写 1 */
#define ENCODER_SAMPLE_MS       10      /* 速度采样周期(ms) */

#define WHEEL_DIAMETER_MM   49.0f      /* 车轮直径，按实物改 */
#define PI_F                3.1415926f  /* 圆周率 */

/* TIM3 是四倍频计数：A/B 两相各算上下沿，所以线数要 ×4 */
#define ENCODER_COUNTS_PER_REV  (ENCODER_PPR * 4 * ENCODER_GEAR_RATIO)

/* 用累计计数换算出走了多少毫米（宏，注意参数不要传带副作用的表达式） */
#define mm(total) (int32_t)((float)total * PI_F * WHEEL_DIAMETER_MM / ENCODER_COUNTS_PER_REV);//计算前进多少mm


void    Encoder_Init(void);          /* 只调一次，必须在 MX_TIM3_Init() 之后 */
void    Encoder_Update(void);        /* 主循环周期调用，非阻塞 */
int16_t Encoder_GetDelta(void);      /* 最近一次 Update 的计数增量 */
int32_t Encoder_GetTotal(void);      /* 累计计数（带符号，随时可读） */
int8_t  Encoder_GetDirection(void);  /* 1 正 / -1 反 / 0 停 */
int32_t Encoder_GetSpeedCps(void);   /* 计数/秒 */
float   Encoder_GetSpeedRpm(void);   /* 转/分：cps × 60 ÷ 每转计数 */
float   Encoder_GetSpeedMmps(float wheel_diameter_mm);  /* 线速度 mm/s */
void    Encoder_Reset(void);         /* 计数清零：唯一会写 CNT 的地方 */


#endif
