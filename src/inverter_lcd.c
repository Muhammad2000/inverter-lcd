#include "inverter_lcd.h"

/* ---- HT1621 bus: data is taken on the rising edge of WR ---- */
static void bits(inverter_lcd_t *l, uint16_t v, uint_least8_t n)          /* top bit first */
{
    while (n--) {
        l->pin(LCD_LINE_WR, 0);
        l->pin(LCD_LINE_DATA, (v >> n) & 1);
        l->wait_us(4);
        l->pin(LCD_LINE_WR, 1);
        l->wait_us(4);
    }
}

static void command(inverter_lcd_t *l, uint_least8_t cs, uint_least8_t c)
{
    l->pin(cs, 0); l->wait_us(4);
    bits(l, (uint16_t)(0x800u | (uint16_t)(c << 1)), 12);        /* 100 cccccccc 0 */
    l->pin(cs, 1); l->wait_us(4);
}

static void start_chip(inverter_lcd_t *l, uint_least8_t cs)
{
    static const uint_least8_t c[] = { 0x29, 0x18, 0x05, 0x04, 0x01, 0x03, 0x07 };
    uint_least8_t i, n = (l->type == INVERTER_LCD_COLOR && cs == LCD_LINE_CS) ? 6 : 7;
    for (i = 0; i < n; i++) command(l, cs, c[i]);
}

static void send_leds(inverter_lcd_t *l)        /* BZ and IRQ outputs of the chip */
{
    uint_least8_t cs = l->type == INVERTER_LCD_COLOR ? LCD_LINE_PIN3 : LCD_LINE_CS;
    command(l, cs, (l->leds & 1) ? 0x09 : 0x08);
    command(l, cs, (l->leds & 2) ? 0x88 : 0x80);
}

void inverter_lcd_setup(inverter_lcd_t *l)
{
    l->pin(LCD_LINE_WR, 1); l->pin(LCD_LINE_DATA, 1); l->pin(LCD_LINE_CS, 1);
    if (l->type == INVERTER_LCD_COLOR) l->pin(LCD_LINE_PIN3, 1);
    l->wait_us(500);                         /* shorter: chip 1 can miss its first command */
    start_chip(l, LCD_LINE_CS);
    if (l->type == INVERTER_LCD_COLOR) start_chip(l, LCD_LINE_PIN3);
    send_leds(l);
}

void inverter_lcd_backlight(inverter_lcd_t *l, uint_least8_t on)
{
    if (l->type == INVERTER_LCD_MONO) { l->pin(LCD_LINE_PIN3, on != 0); return; }
    l->leds = on ? 3 : 0;
    send_leds(l);
}

void inverter_lcd_leds(inverter_lcd_t *l, uint_least8_t ac_inv, uint_least8_t charge)
{
    if (l->type != INVERTER_LCD_MONO) return;
    l->leds = (uint_least8_t)((ac_inv ? 1 : 0) | (charge ? 2 : 0));
    send_leds(l);
}

void inverter_lcd_init(inverter_lcd_t *l, uint_least8_t type,
                    void (*pin)(uint_least8_t, uint_least8_t), void (*wait_us)(uint16_t))
{
    l->type = type; l->pin = pin; l->wait_us = wait_us;
    l->leds = type == INVERTER_LCD_COLOR ? 3 : 0;
    inverter_lcd_clear(l);
    inverter_lcd_setup(l);
    inverter_lcd_flush(l);
    if (type == INVERTER_LCD_MONO) inverter_lcd_backlight(l, 1);
}

static void frame(inverter_lcd_t *l, uint_least8_t cs, uint_least8_t first, uint_least8_t n)
{
    l->pin(cs, 0); l->wait_us(4);
    bits(l, 0x140, 9);                       /* 101, address 000000 */
    for (; n--; first++) bits(l, (l->px[first >> 3] >> (first & 7)) & 1, 1);
    l->pin(cs, 1); l->wait_us(4);
}

void inverter_lcd_flush(inverter_lcd_t *l)
{
    if (l->type == INVERTER_LCD_MONO) { frame(l, LCD_LINE_CS, 0, 128); return; }
    frame(l, LCD_LINE_CS, 0, 100);
    frame(l, LCD_LINE_PIN3, 100, 100);
}

/* ---- pixels and digits ---- */
void inverter_lcd_clear(inverter_lcd_t *l) { uint_least8_t i; for (i = 0; i < 25; i++) l->px[i] = 0; }

void inverter_lcd_pixel(inverter_lcd_t *l, uint_least8_t n, uint_least8_t on)
{
    if (n >= (l->type == INVERTER_LCD_MONO ? 128 : 200)) return;
    if (on) l->px[n >> 3] |= (uint_least8_t)(1u << (n & 7));
    else    l->px[n >> 3] &= (uint_least8_t)~(1u << (n & 7));
}

/* first pixel of each digit; offsets of segments a b c d e f g; point, 0 = none */
static const uint_least8_t m_base[8] = { 8, 16, 24, 40, 48, 64, 72, 80 };
static const uint_least8_t m_seg[7]  = { 4, 5, 6, 3, 2, 0, 1 };
static const uint_least8_t m_dot[8]  = { 15, 23, 0, 47, 0, 71, 79, 0 };
static const uint_least8_t c_base[19] = { 0, 8, 16, 28, 36, 44, 56, 64, 72,
                                    180, 172, 164, 156, 144, 136, 128, 116, 108, 100 };
static const uint_least8_t c_seg1[7] = { 3, 7, 5, 0, 1, 2, 6 };        /* digits 0-8, chip 1  */
static const uint_least8_t c_seg2[7] = { 4, 0, 2, 7, 6, 5, 1 };        /* digits 9-18, chip 2 */
static const uint_least8_t c_dot[19] = { 4, 12, 0, 32, 40, 0, 60, 68, 0,
                                   183, 175, 167, 0, 147, 139, 0, 119, 111, 0 };

static uint_least8_t glyph(char c)                 /* bit 0-6 = a-g */
{
    static const uint_least8_t dig[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    static const char    ch[]  = "AbCcdEFGHhIiJLnOoPqrStUuY-_";
    static const uint_least8_t seg[] = { 0x77, 0x7C, 0x39, 0x58, 0x5E, 0x79, 0x71, 0x3D, 0x76, 0x74, 0x06, 0x10,
        0x1E, 0x38, 0x54, 0x3F, 0x5C, 0x73, 0x67, 0x50, 0x6D, 0x78, 0x3E, 0x1C, 0x6E, 0x40, 0x08 };
    uint_least8_t i;
    if (c >= '0' && c <= '9') return dig[c - '0'];
    for (i = 0; ch[i]; i++) if (ch[i] == c) return seg[i];
    return 0;                                /* space and anything unknown */
}

void inverter_lcd_text(inverter_lcd_t *l, uint_least8_t d, const char *s)
{
    uint_least8_t mono = l->type == INVERTER_LCD_MONO, i, g;
    for (; *s && d < (mono ? 8 : 19); s++, d++) {
        g = glyph(*s);
        for (i = 0; i < 7; i++)
            inverter_lcd_pixel(l, mono ? m_base[d] + m_seg[i]
                                     : c_base[d] + (d < 9 ? c_seg1[i] : c_seg2[i]), (g >> i) & 1);
    }
}

void inverter_lcd_point(inverter_lcd_t *l, uint_least8_t d)
{
    uint_least8_t mono = l->type == INVERTER_LCD_MONO, n;
    if (d >= (mono ? 8 : 19)) return;
    n = mono ? m_dot[d] : c_dot[d];
    if (n) inverter_lcd_pixel(l, n, 1);
}

void inverter_lcd_num(inverter_lcd_t *l, uint_least8_t d, uint_least8_t width, int32_t v, uint_least8_t decimals)
{
    char s[12];
    uint_least8_t i, neg = v < 0;
    uint32_t u = neg ? 0u - (uint32_t)v : (uint32_t)v;
    if (width == 0 || width > 10 || decimals >= width) return;
    s[width] = 0;
    for (i = width; i-- > 0; u /= 10) {
        if (u || i + 1 + decimals >= width) s[i] = (char)('0' + u % 10);
        else { s[i] = neg ? '-' : ' '; neg = 0; }
    }
    if (u || neg) for (i = 0; i < width; i++) s[i] = '-';         /* does not fit */
    inverter_lcd_text(l, d, s);
    if (decimals) inverter_lcd_point(l, (uint_least8_t)(d + width - 1 - decimals));
}
