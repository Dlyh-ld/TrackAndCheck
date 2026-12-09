#ifndef __OLED_H
#define __OLED_H

#include "main.h"
#include <stdint.h>

/*
 * ======================= 软件 I2C 引脚配置 =======================
 *   SCL = PB10，SDA = PB11，两个脚都必须配置成「开漏输出 + 上拉」。
 *   建议在外部再接 4.7k 电阻上拉到 3.3V，通信更稳定。
 *   如果要换到别的引脚，只改下面这几组宏即可，oled.c 不需要动。
 * =================================================================
 */

/* SCL 引脚：端口、引脚号、对应端口的时钟使能 */
#ifndef OLED_SCL_GPIO_PORT
#define OLED_SCL_GPIO_PORT              GPIOB
#define OLED_SCL_GPIO_PIN               GPIO_PIN_10
#define OLED_SCL_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#endif

/* SDA 引脚：端口、引脚号、对应端口的时钟使能 */
#ifndef OLED_SDA_GPIO_PORT
#define OLED_SDA_GPIO_PORT              GPIOB
#define OLED_SDA_GPIO_PIN               GPIO_PIN_11
#define OLED_SDA_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#endif

/* SSD1306 的 I2C 从机地址（7 位地址 0x3C 左移一位） */
#ifndef OLED_I2C_ADDRESS
#define OLED_I2C_ADDRESS                0x78U
#endif

/* 软件 I2C 的延时循环次数：数字越大 SCL 越慢，
   通信不稳定时可以适当加大（例如 8 或 10） */
#ifndef OLED_I2C_DELAY_LOOPS
#define OLED_I2C_DELAY_LOOPS            4U
#endif

/* 屏幕对比度/亮度，范围 0x00 ~ 0xFF */
#ifndef OLED_CONTRAST
#define OLED_CONTRAST                   0xCFU
#endif

/*
 * 可选的复位脚：如果 OLED 模块带独立 RES 引脚，
 * 需要在包含本文件之前把这三个宏都定义好，
 * 否则该引脚不会被使用（当前工程没有使用 RES）。
 */
#ifdef OLED_RES_GPIO_PORT
#ifndef OLED_RES_GPIO_PIN
#error "OLED_RES_GPIO_PIN is required when OLED_RES_GPIO_PORT is defined"
#endif
#ifndef OLED_RES_GPIO_CLK_ENABLE
#error "OLED_RES_GPIO_CLK_ENABLE is required when OLED_RES_GPIO_PORT is defined"
#endif
#endif

/* 屏幕分辨率：128 × 64，显存按「页」组织，每页 8 行像素 */
#define OLED_WIDTH                      128U
#define OLED_HEIGHT                     64U
#define OLED_PAGES                      (OLED_HEIGHT / 8U)

/*
 * 坐标系统（所有绘图/显示函数通用）：
 *   x ：0 ~ 127，列，从左到右
 *   y ：0 ~ 63 ，行，从上到下
 *   size1（字号）：可选 8 / 12 / 16 / 24
 *                  字宽分别为 6 / 6 / 8 / 12 像素，字高等于 size1
 */

/* 引脚电平操作：置高 / 拉低（开漏输出时靠外部上拉拉高） */
#define OLED_SCL_HIGH()                 HAL_GPIO_WritePin(OLED_SCL_GPIO_PORT, OLED_SCL_GPIO_PIN, GPIO_PIN_SET)
#define OLED_SCL_LOW()                  HAL_GPIO_WritePin(OLED_SCL_GPIO_PORT, OLED_SCL_GPIO_PIN, GPIO_PIN_RESET)
#define OLED_SDA_HIGH()                 HAL_GPIO_WritePin(OLED_SDA_GPIO_PORT, OLED_SDA_GPIO_PIN, GPIO_PIN_SET)
#define OLED_SDA_LOW()                  HAL_GPIO_WritePin(OLED_SDA_GPIO_PORT, OLED_SDA_GPIO_PIN, GPIO_PIN_RESET)

/* I2C 传输时的控制字节：0x00 = 后面跟的是命令，0x40 = 后面跟的是显存数据 */
#define OLED_CMD                        0U
#define OLED_DATA                       1U

/* 显示模式：1 = 正常（亮字黑底），0 = 反色（黑字亮底） */
#define OLED_MODE_NORMAL                1U
#define OLED_MODE_INVERSE               0U

/*
 * 显存：所有画点、写字函数只修改这个数组，
 * 必须调用 OLED_Refresh() 才会真正通过 I2C 送到屏幕上。
 */
extern uint8_t OLED_GRAM[OLED_WIDTH][OLED_PAGES];

/* ---------- 初始化与显示控制 ---------- */
void OLED_Init(void);                   /* 上电初始化（内部有 100ms 延时），必须最先调用 */
void OLED_Clear(void);                  /* 清空显存并刷新一屏 */
void OLED_Refresh(void);                /* 把显存整屏刷新到屏幕，软件 I2C 约 40ms */
void OLED_DisPlay_On(void);             /* 打开显示 */
void OLED_DisPlay_Off(void);            /* 关闭显示（省电） */
void OLED_ColorTurn(uint8_t i);         /* 颜色反转：0 = 正常，1 = 反色 */
void OLED_DisplayTurn(uint8_t i);       /* 屏幕翻转：0 = 正向，1 = 上下/左右翻转 */
void OLED_SetContrast(uint8_t contrast);/* 设置对比度 0x00 ~ 0xFF */

/* ---------- 底层操作 ---------- */
void OLED_WR_Byte(uint8_t dat, uint8_t mode);   /* 写一个字节：模式取 OLED_CMD / OLED_DATA */
void OLED_SetPos(uint8_t x, uint8_t y);         /* 设置显存写入位置 */

/* ---------- 基础绘图 ---------- */
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t);          /* 画点：t 非 0 亮，0 灭 */
void OLED_ClearPoint(uint8_t x, uint8_t y);                    /* 清除一个点 */
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);  /* 画直线 */
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r);         /* 画圆：圆心(x,y)，半径 r */

/* ---------- 字符与数字（size1 取 8 / 12 / 16 / 24） ---------- */
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);
void OLED_ShowChar6x8(uint8_t x, uint8_t y, uint8_t chr, uint8_t mode);  /* 6x8 小字，等价 size1=8 */
void OLED_ShowString(uint8_t x, uint8_t y, const char *chr, uint8_t size1, uint8_t mode);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
                                                    /* 显示无符号数，len 是位数，不足补 0 */
void OLED_ShowSignedNum(uint8_t x, uint8_t y, int32_t num, uint8_t len, uint8_t size1, uint8_t mode);
                                                    /* 显示有符号数，负数会自动加 '-' */
void OLED_ShowHexNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
                                                    /* 显示十六进制，len 是十六进制位数 */

/* ---------- 汉字与图片 ---------- */
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode);
                                                    /* num 是 oledfont.h 里的汉字序号 */
void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, const uint8_t *bmp, uint8_t mode);
                                                    /* 显示位图，bmp 按「页优先」排列 */

/* ---------- 滚动 ---------- */
void OLED_ScrollLeft(uint8_t columns);  /* 整屏左移 columns 列（逐列搬移显存后刷新） */

#endif
