/* ST7789 1.54" 240x240 SPI driver - STM32 HAL
 * Chân: SPI2 (PB13 SCK, PB15 MOSI), TFT_CS (PA11), TFT_DC (PA12), TFT_RST (PA15)
 * Hỗ trợ font ASCII 5x7 và font Tiếng Việt UTF-8 khử răng cưa (font_vn.h).
 */
#ifndef ST7789_H
#define ST7789_H

#include "main.h"
#include <stdint.h>

#define ST7789_SPI       hspi2
#define ST7789_WIDTH     240
#define ST7789_HEIGHT    240
#define ST7789_ROTATION  0      /* 0..3 - đổi nếu hình bị xoay / lệch */

/* Màu RGB565 cơ bản */
#define RGB565(r, g, b)  ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define C_BLACK   0x0000
#define C_WHITE   0xFFFF
#define C_RED     0xF800
#define C_GREEN   0x07E0
#define C_BLUE    0x001F
#define C_YELLOW  0xFFE0
#define C_CYAN    0x07FF
#define C_MAGENTA 0xF81F
#define C_ORANGE  0xFD20
#define C_GRAY    0x8410
#define C_DGRAY   0x39E7

/* Bảng màu giao diện tối dịu mắt (Dark Slate Theme) */
#define UI_BG      RGB565(13, 17, 23)
#define UI_PANEL   RGB565(23, 30, 40)
#define UI_SEL     RGB565(30, 54, 78)
#define UI_BORDER  RGB565(48, 60, 74)
#define UI_ACCENT  RGB565(76, 182, 224)
#define UI_TEXT    RGB565(232, 238, 244)
#define UI_MUTED   RGB565(132, 146, 162)
#define UI_OK      RGB565(58, 186, 112)
#define UI_WARN    RGB565(230, 168, 56)
#define UI_STOP    RGB565(216, 82, 82)

extern SPI_HandleTypeDef ST7789_SPI;

void ST7789_Init(void);
void ST7789_SetRotation(uint8_t r);
void ST7789_FillScreen(uint16_t color);
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawHLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color);
void ST7789_DrawVLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color);
void ST7789_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/* Font 5x7 ASCII nhanh cho số & ký hiệu nhỏ (scale 1..4) */
void ST7789_DrawChar(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
void ST7789_DrawString(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale);

/* Font Tiếng Việt UTF-8 mượt (cao 21*scale px, scale 1..2) */
uint16_t ST7789_TextWidthVN(const char *utf8, uint8_t scale);
void     ST7789_DrawVN(uint16_t x, uint16_t y, const char *utf8, uint16_t fg, uint16_t bg, uint8_t scale);
void     ST7789_DrawVNCenter(uint16_t y, const char *utf8, uint16_t fg, uint16_t bg, uint8_t scale);

#endif
