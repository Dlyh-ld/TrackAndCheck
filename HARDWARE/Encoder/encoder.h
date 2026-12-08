#ifndef __ENCODER_H
#define __ENCODER_H


#include "main.h"

#define ENCODER_PPR             13      /* 编码器单相每转脉冲数 */
#define ENCODER_GEAR_RATIO      20      /* 减速比；直连电机写 1 */
#define ENCODER_SAMPLE_MS       10      /* 速度采样周期(ms) */

#define WHEEL_DIAMETER_MM   65.0f      /* 车轮直径，按实物改 */
#define PI_F                3.1415926f

#define ENCODER_COUNTS_PER_REV  (ENCODER_PPR * 4 * ENCODER_GEAR_RATIO)
#define mm(total) (int32_t)((float)total * PI_F * WHEEL_DIAMETER_MM / ENCODER_COUNTS_PER_REV);


void    Encoder_Init(void);          /* 只调一次，必须在 MX_TIM3_Init() 之后 */
void    Encoder_Update(void);        /* 主循环周期调用，非阻塞 */
int16_t Encoder_GetDelta(void);      /* 最近一次 Update 的计数增量 */
int32_t Encoder_GetTotal(void);      /* 累计计数（带符号，随时可读） */
int8_t  Encoder_GetDirection(void);  /* 1 正 / -1 反 / 0 停 */
int32_t Encoder_GetSpeedCps(void);   /* 计数/秒 */
float   Encoder_GetSpeedRpm(void);   /* 转/分 */
float   Encoder_GetSpeedMmps(float wheel_diameter_mm);  /* 线速度 mm/s */
void    Encoder_Reset(void);         /* 唯一会写 CNT 的地方 */



#endif
