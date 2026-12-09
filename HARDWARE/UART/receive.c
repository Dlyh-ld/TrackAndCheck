#include "receive.h"


extern UART_HandleTypeDef huart1;

static uint8_t  s_byte;          /* 中断接收缓冲 */
static uint8_t  s_state = 0;     /* 0 等AA 1 等AA 2 数据 3 校验 4 结束 */
static uint8_t  s_data;
static uint8_t  s_check;
static volatile uint8_t  s_ready;   /* 1 = 有一帧 */
static volatile uint8_t  s_out;
static volatile uint32_t s_ok, s_err;

void UartRx_Init(void)
{
    s_state = 0;
    s_ready = 0;
    s_ok    = 0;
    s_err   = 0;
    (void)HAL_UART_Receive_IT(&huart1, &s_byte, 1);   /* 挂上第一字节 */
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) return;

    switch (s_state)
    {
    case 0:                                     /* 等第 1 个 0xAA */
        if (s_byte == UART_HEAD1) s_state = 1;
        break;

    case 1:                                     /* 等第 2 个 0xAA */
        if      (s_byte == UART_HEAD2) s_state = 2;
        else if (s_byte == UART_HEAD1) s_state = 1;   /* AA AA AA 也能接上 */
        else                           s_state = 0;
        break;

    case 2:                                     /* 数据位 */
        s_data  = s_byte;
        s_state = 3;
        break;

    case 3:                                     /* 校验位：AA^AA^数据 = 数据 */
        s_check = s_byte;
        if (s_check == (uint8_t)(UART_HEAD1 ^ UART_HEAD2 ^ s_data)) s_state = 4;
        else { s_err++; s_state = 0; }
        break;

    case 4:                                     /* 结束位 */
        if (s_byte == UART_TAIL)
        {
            s_out   = s_data;
            s_ready = 1;
            s_ok++;
        }
        else s_err++;
        s_state = 0;
        break;

    default:
        s_state = 0;
        break;
    }

    (void)HAL_UART_Receive_IT(&huart1, &s_byte, 1);   /* 必须重新挂，否则只收一帧 */
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) return;

    __HAL_UART_CLEAR_OREFLAG(huart);
    s_state = 0;
    (void)HAL_UART_Receive_IT(&huart1, &s_byte, 1);
}

uint8_t UartRx_Poll(uint8_t *data)
{
    if (!s_ready) return 0;

    s_ready = 0;
    if (data != 0) *data = s_out;
    return 1;
}

uint32_t UartRx_OkCount(void)  { return s_ok;  }
uint32_t UartRx_ErrCount(void) { return s_err; }




