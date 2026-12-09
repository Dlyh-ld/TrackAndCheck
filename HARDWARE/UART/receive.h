#ifndef __RECEIVE_H
#define __RECEIVE_H

#include "main.h"
#include <stdint.h>

/*
 * ============================ 帧格式 ============================
 *   0xAA 0xAA | 数据位 | 校验位 | 0xFF
 *
 *   校验 = 0xAA ^ 0xAA ^ 数据位 = 数据位（两个帧头异或结果为 0）
 *   例：AA AA 01 01 FF  →  数据位 0x01，校验位 0x01
 *
 *   串口参数：115200，8 数据位，无校验，1 停止位
 *
 *   实现方式：USART1 中断逐字节接收，状态机匹配帧头和帧尾，
 *   校验失败或帧尾不对只累加错误计数，不影响下一次接收。
 * ================================================================
 */

#define UART_HEAD1   0xAAU      /* 帧头第 1 字节 */
#define UART_HEAD2   0xAAU      /* 帧头第 2 字节 */
#define UART_TAIL    0xFFU      /* 帧尾 */

void    UartRx_Init(void);              /* 初始化并挂上第一次接收（只调一次） */
uint8_t UartRx_Poll(uint8_t *data);     /* 有合法帧返回 1，*data = 数据位 */
uint32_t UartRx_OkCount(void);          /* 累计收到的合法帧数 */
uint32_t UartRx_ErrCount(void);         /* 累计校验/帧尾出错的帧数 */
	

#endif

