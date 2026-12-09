#ifndef __RECEIVE_H
#define __RECEIVE_H

#include "main.h"
#include <stdint.h>

#define UART_HEAD1   0xAAU
#define UART_HEAD2   0xAAU
#define UART_TAIL    0xFFU

void    UartRx_Init(void);
uint8_t UartRx_Poll(uint8_t *data);   /* 有合法帧返回 1，*data = 数据位 */
uint32_t UartRx_OkCount(void);
uint32_t UartRx_ErrCount(void);
	

#endif

