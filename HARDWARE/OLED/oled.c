#include "oled.h"
#include "oledfont.h"

#include <string.h>

uint8_t OLED_GRAM[OLED_WIDTH][OLED_PAGES];
static uint8_t OLED_Line[OLED_WIDTH];

static void OLED_I2C_Delay(void)
{
  volatile uint32_t i = OLED_I2C_DELAY_LOOPS;

  while (i--)
  {
  }
}

static void OLED_I2C_Start(void)
{
  OLED_SDA_HIGH();
  OLED_SCL_HIGH();
  OLED_I2C_Delay();
  OLED_SDA_LOW();
  OLED_I2C_Delay();
  OLED_SCL_LOW();
  OLED_I2C_Delay();
}

static void OLED_I2C_Stop(void)
{
  OLED_SCL_LOW();
  OLED_SDA_LOW();
  OLED_I2C_Delay();
  OLED_SCL_HIGH();
  OLED_I2C_Delay();
  OLED_SDA_HIGH();
  OLED_I2C_Delay();
}

static void OLED_I2C_WriteByte(uint8_t dat)
{
  uint8_t i;

  for (i = 0; i < 8U; i++)
  {
    if ((dat & 0x80U) != 0U)
    {
      OLED_SDA_HIGH();
    }
    else
    {
      OLED_SDA_LOW();
    }

    OLED_I2C_Delay();
    OLED_SCL_HIGH();
    OLED_I2C_Delay();
    OLED_SCL_LOW();
    OLED_I2C_Delay();
    dat <<= 1;
  }

  /* The example does not read ACK, so only generate the ninth clock. */
  OLED_SDA_HIGH();
  OLED_I2C_Delay();
  OLED_SCL_HIGH();
  OLED_I2C_Delay();
  OLED_SCL_LOW();
  OLED_I2C_Delay();
}

static void OLED_I2C_WriteBuffer(uint8_t control, const uint8_t *data, uint16_t len)
{
  uint16_t i;

  OLED_I2C_Start();
  OLED_I2C_WriteByte(OLED_I2C_ADDRESS);
  OLED_I2C_WriteByte(control);

  for (i = 0; i < len; i++)
  {
    OLED_I2C_WriteByte(data[i]);
  }

  OLED_I2C_Stop();
}

static void OLED_I2C_Recover(void)
{
  uint8_t i;

  OLED_SDA_HIGH();

  for (i = 0; i < 9U; i++)
  {
    OLED_SCL_LOW();
    OLED_I2C_Delay();
    OLED_SCL_HIGH();
    OLED_I2C_Delay();
  }

  OLED_I2C_Stop();
}

static void OLED_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  OLED_SCL_GPIO_CLK_ENABLE();
  OLED_SDA_GPIO_CLK_ENABLE();

  OLED_SCL_HIGH();
  OLED_SDA_HIGH();

  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

  GPIO_InitStruct.Pin = OLED_SCL_GPIO_PIN;
  HAL_GPIO_Init(OLED_SCL_GPIO_PORT, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = OLED_SDA_GPIO_PIN;
  HAL_GPIO_Init(OLED_SDA_GPIO_PORT, &GPIO_InitStruct);

#ifdef OLED_RES_GPIO_PORT
  OLED_RES_GPIO_CLK_ENABLE();
  HAL_GPIO_WritePin(OLED_RES_GPIO_PORT, OLED_RES_GPIO_PIN, GPIO_PIN_SET);

  GPIO_InitStruct.Pin = OLED_RES_GPIO_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(OLED_RES_GPIO_PORT, &GPIO_InitStruct);
#endif
}

static void OLED_Reset(void)
{
#ifdef OLED_RES_GPIO_PORT
  HAL_GPIO_WritePin(OLED_RES_GPIO_PORT, OLED_RES_GPIO_PIN, GPIO_PIN_RESET);
  HAL_Delay(100);
  HAL_GPIO_WritePin(OLED_RES_GPIO_PORT, OLED_RES_GPIO_PIN, GPIO_PIN_SET);
  HAL_Delay(100);
#endif
}

void OLED_WR_Byte(uint8_t dat, uint8_t mode)
{
  uint8_t control = (mode == OLED_DATA) ? 0x40U : 0x00U;

  OLED_I2C_WriteBuffer(control, &dat, 1U);
}

void OLED_SetContrast(uint8_t contrast)
{
  OLED_WR_Byte(0x81U, OLED_CMD);
  OLED_WR_Byte(contrast, OLED_CMD);
}

void OLED_ColorTurn(uint8_t i)
{
  OLED_WR_Byte((i == 0U) ? 0xA6U : 0xA7U, OLED_CMD);
}

void OLED_DisplayTurn(uint8_t i)
{
  if (i == 0U)
  {
    OLED_WR_Byte(0xC8U, OLED_CMD);
    OLED_WR_Byte(0xA1U, OLED_CMD);
  }
  else
  {
    OLED_WR_Byte(0xC0U, OLED_CMD);
    OLED_WR_Byte(0xA0U, OLED_CMD);
  }
}

void OLED_DisPlay_On(void)
{
  OLED_WR_Byte(0x8DU, OLED_CMD);
  OLED_WR_Byte(0x14U, OLED_CMD);
  OLED_WR_Byte(0xAFU, OLED_CMD);
}

void OLED_DisPlay_Off(void)
{
  OLED_WR_Byte(0x8DU, OLED_CMD);
  OLED_WR_Byte(0x10U, OLED_CMD);
  OLED_WR_Byte(0xAEU, OLED_CMD);
}

void OLED_Refresh(void)
{
  uint8_t page;
  uint8_t x;
  uint8_t start_col = 0x00U;
  uint8_t end_col = 0x10U;

  for (page = 0; page < OLED_PAGES; page++)
  {
    for (x = 0; x < OLED_WIDTH; x++)
    {
      OLED_Line[x] = OLED_GRAM[x][page];
    }

    OLED_WR_Byte((uint8_t)(0xB0U + page), OLED_CMD);
    OLED_WR_Byte(start_col, OLED_CMD);
    OLED_WR_Byte(end_col, OLED_CMD);
    OLED_I2C_WriteBuffer(0x40U, OLED_Line, OLED_WIDTH);
  }
}

void OLED_Clear(void)
{
  memset(OLED_GRAM, 0, sizeof(OLED_GRAM));
  OLED_Refresh();
}

void OLED_SetPos(uint8_t x, uint8_t y)
{
  OLED_WR_Byte((uint8_t)(0xB0U + (y / 8U)), OLED_CMD);
  OLED_WR_Byte((uint8_t)(x & 0x0FU), OLED_CMD);
  OLED_WR_Byte((uint8_t)(0x10U + ((x >> 4U) & 0x0FU)), OLED_CMD);
}

void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t)
{
  uint8_t page;
  uint8_t mask;

  if ((x >= OLED_WIDTH) || (y >= OLED_HEIGHT))
  {
    return;
  }

  page = y / 8U;
  mask = (uint8_t)(1U << (y & 0x07U));

  if (t != 0U)
  {
    OLED_GRAM[x][page] |= mask;
  }
  else
  {
    OLED_GRAM[x][page] &= (uint8_t)~mask;
  }
}

void OLED_ClearPoint(uint8_t x, uint8_t y)
{
  OLED_DrawPoint(x, y, 0U);
}

void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode)
{
  int16_t x = (int16_t)x1;
  int16_t y = (int16_t)y1;
  int16_t dx = (int16_t)((x2 > x1) ? (x2 - x1) : (x1 - x2));
  int16_t sx = (x1 < x2) ? 1 : -1;
  int16_t dy = (int16_t)-((y2 > y1) ? (y2 - y1) : (y1 - y2));
  int16_t sy = (y1 < y2) ? 1 : -1;
  int16_t err = (int16_t)(dx + dy);
  int16_t e2;

  while (1)
  {
    OLED_DrawPoint((uint8_t)x, (uint8_t)y, mode);

    if ((x == (int16_t)x2) && (y == (int16_t)y2))
    {
      break;
    }

    e2 = (int16_t)(err * 2);
    if (e2 >= dy)
    {
      err += dy;
      x += sx;
    }
    if (e2 <= dx)
    {
      err += dx;
      y += sy;
    }
  }
}

void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r)
{
  int16_t a = 0;
  int16_t b = (int16_t)r;
  int16_t d = (int16_t)(1 - b);

  while (a <= b)
  {
    OLED_DrawPoint((uint8_t)(x + a), (uint8_t)(y + b), 1U);
    OLED_DrawPoint((uint8_t)(x + b), (uint8_t)(y + a), 1U);
    OLED_DrawPoint((uint8_t)(x - a), (uint8_t)(y + b), 1U);
    OLED_DrawPoint((uint8_t)(x - b), (uint8_t)(y + a), 1U);
    OLED_DrawPoint((uint8_t)(x + a), (uint8_t)(y - b), 1U);
    OLED_DrawPoint((uint8_t)(x + b), (uint8_t)(y - a), 1U);
    OLED_DrawPoint((uint8_t)(x - a), (uint8_t)(y - b), 1U);
    OLED_DrawPoint((uint8_t)(x - b), (uint8_t)(y - a), 1U);

    if (d < 0)
    {
      d = (int16_t)(d + (2 * a) + 3);
    }
    else
    {
      d = (int16_t)(d + (2 * (a - b)) + 5);
      b--;
    }
    a++;
  }
}

static uint8_t OLED_CharWidth(uint8_t size1)
{
  if (size1 == 8U)
  {
    return 6U;
  }

  return (uint8_t)(size1 / 2U);
}

static uint8_t OLED_CharBytes(uint8_t size1)
{
  switch (size1)
  {
    case 8U:
      return 6U;
    case 12U:
      return 12U;
    case 16U:
      return 16U;
    case 24U:
      return 36U;
    default:
      return 0U;
  }
}

void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode)
{
  uint8_t i;
  uint8_t bit;
  uint8_t temp;
  uint8_t bytes;
  uint8_t width;
  uint8_t x0 = x;
  uint8_t y0 = y;
  uint8_t chr1;

  if ((chr < 32U) || (chr > 126U))
  {
    chr = (uint8_t)'?';
  }

  bytes = OLED_CharBytes(size1);
  width = OLED_CharWidth(size1);
  if ((bytes == 0U) || (width == 0U))
  {
    return;
  }

  chr1 = (uint8_t)(chr - 32U);

  for (i = 0; i < bytes; i++)
  {
    switch (size1)
    {
      case 8U:
        temp = asc2_0806[chr1][i];
        break;
      case 12U:
        temp = asc2_1206[chr1][i];
        break;
      case 16U:
        temp = asc2_1608[chr1][i];
        break;
      case 24U:
        temp = asc2_2412[chr1][i];
        break;
      default:
        return;
    }

    for (bit = 0; bit < 8U; bit++)
    {
      if ((temp & 0x01U) != 0U)
      {
        OLED_DrawPoint(x, y, mode);
      }
      else
      {
        OLED_DrawPoint(x, y, (uint8_t)!mode);
      }
      temp >>= 1;
      y++;
    }

    x++;
    if ((x - x0) == width)
    {
      x = x0;
      y0 = (uint8_t)(y0 + 8U);
    }
    y = y0;
  }
}

void OLED_ShowChar6x8(uint8_t x, uint8_t y, uint8_t chr, uint8_t mode)
{
  OLED_ShowChar(x, y, chr, 8U, mode);
}

void OLED_ShowString(uint8_t x, uint8_t y, const char *chr, uint8_t size1, uint8_t mode)
{
  uint8_t width = OLED_CharWidth(size1);

  if ((chr == 0) || (width == 0U))
  {
    return;
  }

  while ((*chr >= 32) && (*chr <= 126))
  {
    OLED_ShowChar(x, y, (uint8_t)*chr, size1, mode);
    x = (uint8_t)(x + width);
    chr++;
  }
}

static uint32_t OLED_Pow10(uint8_t n)
{
  uint32_t result = 1U;

  while (n--)
  {
    result *= 10U;
  }

  return result;
}

void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
  uint8_t i;
  uint8_t digit;
  uint8_t width = OLED_CharWidth(size1);
  uint32_t divisor;

  for (i = 0; i < len; i++)
  {
    divisor = OLED_Pow10((uint8_t)(len - i - 1U));
    digit = (uint8_t)((num / divisor) % 10U);
    OLED_ShowChar((uint8_t)(x + (width * i)), y, (uint8_t)('0' + digit), size1, mode);
  }
}

void OLED_ShowSignedNum(uint8_t x, uint8_t y, int32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
  uint8_t width = OLED_CharWidth(size1);
  uint32_t value;

  if (num < 0)
  {
    OLED_ShowChar(x, y, (uint8_t)'-', size1, mode);
    x = (uint8_t)(x + width);
    value = (uint32_t)(-num);
  }
  else
  {
    value = (uint32_t)num;
  }

  OLED_ShowNum(x, y, value, len, size1, mode);
}

void OLED_ShowHexNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
  uint8_t i;
  uint8_t digit;
  uint8_t width = OLED_CharWidth(size1);

  for (i = 0; i < len; i++)
  {
    digit = (uint8_t)((num >> (4U * (len - i - 1U))) & 0x0FU);
    if (digit < 10U)
    {
      digit = (uint8_t)('0' + digit);
    }
    else
    {
      digit = (uint8_t)('A' + digit - 10U);
    }
    OLED_ShowChar((uint8_t)(x + (width * i)), y, digit, size1, mode);
  }
}

void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode)
{
  const uint8_t *font;
  uint16_t i;
  uint16_t bytes;
  uint8_t bit;
  uint8_t temp;
  uint8_t x0 = x;
  uint8_t y0 = y;

  switch (size1)
  {
    case 16U:
      font = Hzk1[num];
      break;
    case 24U:
      font = Hzk2[num];
      break;
    case 32U:
      font = Hzk3[num];
      break;
    case 64U:
      font = Hzk4[num];
      break;
    default:
      return;
  }

  bytes = (uint16_t)(size1 * size1 / 8U);

  for (i = 0; i < bytes; i++)
  {
    temp = font[i];
    for (bit = 0; bit < 8U; bit++)
    {
      if ((temp & 0x01U) != 0U)
      {
        OLED_DrawPoint(x, y, mode);
      }
      else
      {
        OLED_DrawPoint(x, y, (uint8_t)!mode);
      }
      temp >>= 1;
      y++;
    }

    x++;
    if ((x - x0) == size1)
    {
      x = x0;
      y0 = (uint8_t)(y0 + 8U);
    }
    y = y0;
  }
}

void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, const uint8_t *bmp, uint8_t mode)
{
  uint8_t page;
  uint8_t col;
  uint8_t bit;
  uint8_t temp;
  uint16_t index = 0;
  uint8_t pages = (uint8_t)(sizey / 8U + ((sizey % 8U) ? 1U : 0U));

  if (bmp == 0)
  {
    return;
  }

  for (page = 0; page < pages; page++)
  {
    for (col = 0; col < sizex; col++)
    {
      temp = bmp[index++];
      for (bit = 0; bit < 8U; bit++)
      {
        if ((temp & 0x01U) != 0U)
        {
          OLED_DrawPoint((uint8_t)(x + col), (uint8_t)(y + page * 8U + bit), mode);
        }
        else
        {
          OLED_DrawPoint((uint8_t)(x + col), (uint8_t)(y + page * 8U + bit), (uint8_t)!mode);
        }
        temp >>= 1;
      }
    }
  }
}

void OLED_ScrollLeft(uint8_t columns)
{
  uint8_t page;
  uint8_t x;

  while (columns--)
  {
    for (page = 0; page < OLED_PAGES; page++)
    {
      for (x = 0; x < (OLED_WIDTH - 1U); x++)
      {
        OLED_GRAM[x][page] = OLED_GRAM[x + 1U][page];
      }
      OLED_GRAM[OLED_WIDTH - 1U][page] = 0U;
    }
  }

  OLED_Refresh();
}

void OLED_Init(void)
{
  HAL_Delay(100);
  OLED_GPIO_Init();
  OLED_I2C_Recover();
  OLED_Reset();

  OLED_WR_Byte(0xAEU, OLED_CMD);
  OLED_WR_Byte(0x00U, OLED_CMD);
  OLED_WR_Byte(0x10U, OLED_CMD);
  OLED_WR_Byte(0x40U, OLED_CMD);
  OLED_SetContrast(OLED_CONTRAST);
  OLED_WR_Byte(0xA1U, OLED_CMD);
  OLED_WR_Byte(0xC8U, OLED_CMD);
  OLED_WR_Byte(0xA6U, OLED_CMD);
  OLED_WR_Byte(0xA8U, OLED_CMD);
  OLED_WR_Byte(0x3FU, OLED_CMD);
  OLED_WR_Byte(0xD3U, OLED_CMD);
  OLED_WR_Byte(0x00U, OLED_CMD);
  OLED_WR_Byte(0xD5U, OLED_CMD);
  OLED_WR_Byte(0x80U, OLED_CMD);
  OLED_WR_Byte(0xD9U, OLED_CMD);
  OLED_WR_Byte(0xF1U, OLED_CMD);
  OLED_WR_Byte(0xDAU, OLED_CMD);
  OLED_WR_Byte(0x12U, OLED_CMD);
  OLED_WR_Byte(0xDBU, OLED_CMD);
  OLED_WR_Byte(0x30U, OLED_CMD);
  OLED_WR_Byte(0x20U, OLED_CMD);
  OLED_WR_Byte(0x02U, OLED_CMD);
  OLED_WR_Byte(0x8DU, OLED_CMD);
  OLED_WR_Byte(0x14U, OLED_CMD);

  OLED_Clear();
  OLED_WR_Byte(0xAFU, OLED_CMD);
}
