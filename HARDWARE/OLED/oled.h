#ifndef __OLED_H
#define __OLED_H

#include "main.h"
#include <stdint.h>

/*
 * Software I2C pin configuration.
 * Change these four macros when the OLED is moved to another port/pin.
 * Both lines must be configured as open-drain with pull-up.
 */
#ifndef OLED_SCL_GPIO_PORT
#define OLED_SCL_GPIO_PORT              GPIOB
#define OLED_SCL_GPIO_PIN               GPIO_PIN_10
#define OLED_SCL_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#endif

#ifndef OLED_SDA_GPIO_PORT
#define OLED_SDA_GPIO_PORT              GPIOB
#define OLED_SDA_GPIO_PIN               GPIO_PIN_11
#define OLED_SDA_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#endif

#ifndef OLED_I2C_ADDRESS
#define OLED_I2C_ADDRESS                0x78U
#endif

#ifndef OLED_I2C_DELAY_LOOPS
#define OLED_I2C_DELAY_LOOPS            4U
#endif

#ifndef OLED_CONTRAST
#define OLED_CONTRAST                   0xCFU
#endif

/*
 * Optional reset pin. Define all three macros before including this file
 * when the OLED module has a separate RES pin.
 */
#ifdef OLED_RES_GPIO_PORT
#ifndef OLED_RES_GPIO_PIN
#error "OLED_RES_GPIO_PIN is required when OLED_RES_GPIO_PORT is defined"
#endif
#ifndef OLED_RES_GPIO_CLK_ENABLE
#error "OLED_RES_GPIO_CLK_ENABLE is required when OLED_RES_GPIO_PORT is defined"
#endif
#endif

#define OLED_WIDTH                      128U
#define OLED_HEIGHT                     64U
#define OLED_PAGES                      (OLED_HEIGHT / 8U)

#define OLED_SCL_HIGH()                 HAL_GPIO_WritePin(OLED_SCL_GPIO_PORT, OLED_SCL_GPIO_PIN, GPIO_PIN_SET)
#define OLED_SCL_LOW()                  HAL_GPIO_WritePin(OLED_SCL_GPIO_PORT, OLED_SCL_GPIO_PIN, GPIO_PIN_RESET)
#define OLED_SDA_HIGH()                 HAL_GPIO_WritePin(OLED_SDA_GPIO_PORT, OLED_SDA_GPIO_PIN, GPIO_PIN_SET)
#define OLED_SDA_LOW()                  HAL_GPIO_WritePin(OLED_SDA_GPIO_PORT, OLED_SDA_GPIO_PIN, GPIO_PIN_RESET)

#define OLED_CMD                        0U
#define OLED_DATA                       1U

/* Keep the mode convention used by the example: 1 = normal, 0 = inverted. */
#define OLED_MODE_NORMAL                1U
#define OLED_MODE_INVERSE               0U

extern uint8_t OLED_GRAM[OLED_WIDTH][OLED_PAGES];

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_DisPlay_On(void);
void OLED_DisPlay_Off(void);
void OLED_ColorTurn(uint8_t i);
void OLED_DisplayTurn(uint8_t i);
void OLED_SetContrast(uint8_t contrast);

void OLED_WR_Byte(uint8_t dat, uint8_t mode);
void OLED_SetPos(uint8_t x, uint8_t y);

void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t);
void OLED_ClearPoint(uint8_t x, uint8_t y);
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r);

void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);
void OLED_ShowChar6x8(uint8_t x, uint8_t y, uint8_t chr, uint8_t mode);
void OLED_ShowString(uint8_t x, uint8_t y, const char *chr, uint8_t size1, uint8_t mode);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void OLED_ShowSignedNum(uint8_t x, uint8_t y, int32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void OLED_ShowHexNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode);
void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, const uint8_t *bmp, uint8_t mode);
void OLED_ScrollLeft(uint8_t columns);

#endif
