#include "st7789.h"
#include "font5x7.h"
#include "font_vn.h"

#define CS_L()  HAL_GPIO_WritePin(TFT_CS_GPIO_Port,  TFT_CS_Pin,  GPIO_PIN_RESET)
#define CS_H()  HAL_GPIO_WritePin(TFT_CS_GPIO_Port,  TFT_CS_Pin,  GPIO_PIN_SET)
#define DC_C()  HAL_GPIO_WritePin(TFT_DC_GPIO_Port,  TFT_DC_Pin,  GPIO_PIN_RESET)
#define DC_D()  HAL_GPIO_WritePin(TFT_DC_GPIO_Port,  TFT_DC_Pin,  GPIO_PIN_SET)
#define RST_L() HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_RESET)
#define RST_H() HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_SET)

static uint16_t x_off = 0, y_off = 0;
static uint8_t  buf[3200];   /* đủ cho 1 glyph Tiếng Việt scale 2 */

static void tx(const uint8_t *d, uint16_t n)
{
    HAL_SPI_Transmit(&ST7789_SPI, (uint8_t *)d, n, HAL_MAX_DELAY);
}

static void write_cmd(uint8_t c)
{
    CS_L(); DC_C(); tx(&c, 1); CS_H();
}

static void write_data(const uint8_t *d, uint16_t n)
{
    CS_L(); DC_D(); tx(d, n); CS_H();
}

static void write_data1(uint8_t d) { write_data(&d, 1); }

static void set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t d[4];
    x0 += x_off; x1 += x_off; y0 += y_off; y1 += y_off;
    write_cmd(0x2A);                         /* CASET */
    d[0] = x0 >> 8; d[1] = x0; d[2] = x1 >> 8; d[3] = x1;
    write_data(d, 4);
    write_cmd(0x2B);                         /* RASET */
    d[0] = y0 >> 8; d[1] = y0; d[2] = y1 >> 8; d[3] = y1;
    write_data(d, 4);
    write_cmd(0x2C);                         /* RAMWR */
}

void ST7789_SetRotation(uint8_t r)
{
    static const uint8_t madctl[4] = {0x00, 0x60, 0xC0, 0xA0};
    r &= 3;
    write_cmd(0x36);
    write_data1(madctl[r]);
    x_off = (r == 3) ? 80 : 0;
    y_off = (r == 2) ? 80 : 0;
}

void ST7789_Init(void)
{
    CS_H();
    RST_H(); HAL_Delay(5);
    RST_L(); HAL_Delay(20);
    RST_H(); HAL_Delay(150);

    write_cmd(0x01); HAL_Delay(150);         /* SWRESET */
    write_cmd(0x11); HAL_Delay(120);         /* SLPOUT  */
    write_cmd(0x3A); write_data1(0x55);      /* COLMOD: 16 bit/pixel */
    ST7789_SetRotation(ST7789_ROTATION);
    write_cmd(0x21);                         /* INVON (IPS panel) */
    write_cmd(0x13); HAL_Delay(10);          /* NORON   */
    write_cmd(0x29); HAL_Delay(50);          /* DISPON  */

    ST7789_FillScreen(UI_BG);
}

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT || w == 0 || h == 0) return;
    if (x + w > ST7789_WIDTH)  w = ST7789_WIDTH - x;
    if (y + h > ST7789_HEIGHT) h = ST7789_HEIGHT - y;

    uint32_t n = (uint32_t)w * h * 2;
    uint32_t fill = (n < sizeof(buf)) ? n : sizeof(buf);
    for (uint32_t i = 0; i < fill; i += 2) { buf[i] = color >> 8; buf[i + 1] = color; }

    set_window(x, y, x + w - 1, y + h - 1);
    CS_L(); DC_D();
    while (n) {
        uint16_t chunk = (n > sizeof(buf)) ? sizeof(buf) : (uint16_t)n;
        tx(buf, chunk);
        n -= chunk;
    }
    CS_H();
}

void ST7789_FillScreen(uint16_t color)                    { ST7789_FillRect(0, 0, ST7789_WIDTH, ST7789_HEIGHT, color); }
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t c) { ST7789_FillRect(x, y, 1, 1, c); }
void ST7789_DrawHLine(uint16_t x, uint16_t y, uint16_t w, uint16_t c) { ST7789_FillRect(x, y, w, 1, c); }
void ST7789_DrawVLine(uint16_t x, uint16_t y, uint16_t h, uint16_t c) { ST7789_FillRect(x, y, 1, h, c); }

void ST7789_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t c)
{
    ST7789_DrawHLine(x, y, w, c);
    ST7789_DrawHLine(x, y + h - 1, w, c);
    ST7789_DrawVLine(x, y, h, c);
    ST7789_DrawVLine(x + w - 1, y, h, c);
}

void ST7789_DrawChar(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (scale < 1) scale = 1;
    if (scale > 4) scale = 4;
    if (c < 32 || c > 126) c = '?';

    const uint8_t *g = font5x7[c - 32];
    uint16_t cw = 6 * scale, ch = 8 * scale;
    if (x + cw > ST7789_WIDTH || y + ch > ST7789_HEIGHT) return;

    uint8_t *p = buf;
    for (uint16_t py = 0; py < ch; py++) {
        uint8_t row = py / scale;
        for (uint16_t px = 0; px < cw; px++) {
            uint8_t col = px / scale;
            uint16_t color = (col < 5 && row < 7 && (g[col] >> row) & 1) ? fg : bg;
            *p++ = color >> 8;
            *p++ = color;
        }
    }
    set_window(x, y, x + cw - 1, y + ch - 1);
    write_data(buf, cw * ch * 2);
}

void ST7789_DrawString(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale)
{
    while (*s) {
        if (x + 6 * scale > ST7789_WIDTH) { x = 0; y += 8 * scale; }
        ST7789_DrawChar(x, y, *s++, fg, bg, scale);
        x += 6 * scale;
    }
}

/* ===================== Font Tiếng Việt UTF-8 (2-bit AA) ===================== */
static uint16_t utf8_next(const char **ps)
{
    const uint8_t *s = (const uint8_t *)(*ps);
    if (!s[0]) return 0;
    uint16_t cp;
    if ((s[0] & 0x80) == 0) {
        cp = s[0]; (*ps) += 1;
    } else if ((s[0] & 0xE0) == 0xC0 && s[1]) {
        cp = (uint16_t)(((s[0] & 0x1F) << 6) | (s[1] & 0x3F)); (*ps) += 2;
    } else if ((s[0] & 0xF0) == 0xE0 && s[1] && s[2]) {
        cp = (uint16_t)(((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F)); (*ps) += 3;
    } else {
        cp = '?'; (*ps) += 1;
    }
    return cp;
}

static const FontVNGlyph *find_vn_glyph(uint16_t cp)
{
    int lo = 0, hi = FONT_VN_COUNT - 1;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        uint16_t c = font_vn_glyphs[mid].code;
        if (c == cp) return &font_vn_glyphs[mid];
        if (c < cp) lo = mid + 1; else hi = mid - 1;
    }
    return &font_vn_glyphs[0]; /* space fallback */
}

static uint16_t blend565(uint16_t fg, uint16_t bg, uint8_t lvl)
{
    uint32_t fr = (fg >> 11) & 0x1F, fg_ = (fg >> 5) & 0x3F, fb = fg & 0x1F;
    uint32_t br = (bg >> 11) & 0x1F, bg_ = (bg >> 5) & 0x3F, bb = bg & 0x1F;
    uint32_t r = (fr * lvl + br * (3U - lvl)) / 3U;
    uint32_t g = (fg_ * lvl + bg_ * (3U - lvl)) / 3U;
    uint32_t b = (fb * lvl + bb * (3U - lvl)) / 3U;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

uint16_t ST7789_TextWidthVN(const char *utf8, uint8_t scale)
{
    if (scale < 1) scale = 1;
    uint16_t w = 0, cp;
    while ((cp = utf8_next(&utf8)) != 0)
        w += find_vn_glyph(cp)->adv * scale;
    return w;
}

void ST7789_DrawVN(uint16_t x, uint16_t y, const char *utf8, uint16_t fg, uint16_t bg, uint8_t scale)
{
    if (scale < 1) scale = 1;
    if (scale > 2) scale = 2;
    uint16_t pal[4] = { bg, blend565(fg, bg, 1), blend565(fg, bg, 2), fg };

    uint16_t cp;
    while ((cp = utf8_next(&utf8)) != 0) {
        const FontVNGlyph *g = find_vn_glyph(cp);
        uint16_t gw = g->width * scale;
        uint16_t gh = FONT_VN_HEIGHT * scale;
        if (x + gw > ST7789_WIDTH) break;
        if (y + gh <= ST7789_HEIGHT && gw > 0 && (uint32_t)gw * gh * 2 <= sizeof(buf)) {
            uint8_t *p = buf;
            const uint8_t *bmp = &font_vn_bmp[g->offset];
            for (uint16_t py = 0; py < gh; py++) {
                uint16_t sy = py / scale;
                for (uint16_t px = 0; px < gw; px++) {
                    uint16_t sx = px / scale;
                    uint32_t idx = (uint32_t)sy * g->width + sx;
                    uint8_t lvl = (bmp[idx >> 2] >> (6 - ((idx & 3) << 1))) & 0x03;
                    uint16_t c = pal[lvl];
                    *p++ = c >> 8;
                    *p++ = c;
                }
            }
            set_window(x, y, x + gw - 1, y + gh - 1);
            write_data(buf, gw * gh * 2);
        }
        x += g->adv * scale;
    }
}

void ST7789_DrawVNCenter(uint16_t y, const char *utf8, uint16_t fg, uint16_t bg, uint8_t scale)
{
    uint16_t w = ST7789_TextWidthVN(utf8, scale);
    uint16_t x = (w < ST7789_WIDTH) ? (ST7789_WIDTH - w) / 2 : 0;
    ST7789_DrawVN(x, y, utf8, fg, bg, scale);
}
