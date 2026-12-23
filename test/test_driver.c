/* gcc -std=c99 -Wall -Wextra -Isrc test/test_driver.c src/inverter_lcd.c -o test_driver
 * The pins drive model HT1621 chips; what they hold must be what was asked.
 * With an argument: prints the pixel names for the check against the HTML.  */
#include <stdio.h>
#include <string.h>
#include "inverter_lcd.h"
static int bad;
#define CK(c) do { if (!(c)) { bad++; printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)

typedef struct { int cs, n, nc; unsigned long long head; unsigned char ram[128], cmd[64]; } chip_t;
static chip_t ch[2];
static int data, wr, bl, two; static long us;
static void edge(chip_t *c)
{
    int id;
    if (c->cs) return;
    c->n++;
    if (c->n <= 12) c->head = c->head << 1 | (unsigned)data;
    if (c->n < 9) return;
    id = (int)(c->n > 12 ? c->head >> 9 : c->head >> (c->n - 3)) & 7;
    if (id == 5 && c->n > 9) {                 /* data: 4 bits an address, D0 first */
        int a = (int)(c->n >= 12 ? c->head >> 3 : c->head >> (c->n - 9)) & 63, k = c->n - 10 + 4 * a;
        CK(k < 128); if (k < 128) c->ram[k] = (unsigned char)data;
    }
    if (id == 4 && c->n == 12) c->cmd[c->nc++ & 63] = (unsigned char)(c->head >> 1);
}
static void sel(chip_t *c, int v) { if (c->cs && !v) { c->n = 0; c->head = 0; } c->cs = v; }
static void pin(uint_least8_t line, uint_least8_t v)
{
    if (line == LCD_LINE_DATA) data = v;
    else if (line == LCD_LINE_WR) { if (!wr && v) { edge(&ch[0]); if (two) edge(&ch[1]); } wr = v; }
    else if (line == LCD_LINE_CS) sel(&ch[0], v);
    else if (two) sel(&ch[1], v);
    else bl = v;
}
static void wait_us(uint16_t t) { us += t; }
static int ram(int n) { return two && n >= 100 ? ch[1].ram[n - 100] : ch[0].ram[n]; }
static int seg(const int *p) { int i, g = 0; for (i = 0; i < 7; i++) g |= ram(p[i]) << i; return g; }

int main(int argc, char **argv)
{
    inverter_lcd_t l; int t, i, k, d; (void)argv;
    for (t = 0; t < 2; t++) {
        memset(ch, 0, sizeof ch); ch[0].cs = ch[1].cs = 1; two = t; bl = 0;
        inverter_lcd_init(&l, (uint_least8_t)t, pin, wait_us);
        {   static const unsigned char s[] = { 0x29,0x18,5,4,1,3,7,8,0x80 }, a[] = { 0x29,0x18,5,4,1,3 },
                b[] = { 0x29,0x18,5,4,1,3,7,9,0x88 };
            if (!t) CK(ch[0].nc == 9 && !memcmp(ch[0].cmd, s, 9) && bl == 1);
            else CK(ch[0].nc == 6 && !memcmp(ch[0].cmd, a, 6) && ch[1].nc == 9 && !memcmp(ch[1].cmd, b, 9));
        }
        for (i = 0; i < (t ? 200 : 128); i++) {                  /* every pixel lands on itself */
            inverter_lcd_clear(&l); inverter_lcd_pixel(&l, (uint_least8_t)i, 1); inverter_lcd_flush(&l);
            for (k = 0, d = 0; k < (t ? 200 : 128); k++) d += ram(k);
            CK(d == 1 && ram(i));
        }
        inverter_lcd_pixel(&l, 250, 1);
    }
    /* mono: 25.3 right, "bAt" left. Segment pixels written out by hand. */
    two = 0; ch[0].cs = 1; inverter_lcd_init(&l, INVERTER_LCD_MONO, pin, wait_us);
    inverter_lcd_text(&l, 0, "bAt"); inverter_lcd_num(&l, 5, 3, 253, 1); inverter_lcd_flush(&l);
    { int a[] = {12,13,14,11,10,8,9}, r[] = {68,69,70,67,66,64,65}, q[] = {84,85,86,83,82,80,81};
      CK(seg(a) == 0x7C && seg(r) == 0x5B && seg(q) == 0x4F && ram(79) && !ram(71) && !ram(87)); }
    inverter_lcd_clear(&l); inverter_lcd_num(&l, 5, 3, -5, 1); inverter_lcd_flush(&l);
    { int r[] = {68,69,70,67,66,64,65}, m[] = {76,77,78,75,74,72,73}; CK(seg(r) == 0x40 && seg(m) == 0x3F); }
    inverter_lcd_num(&l, 5, 3, 1234, 0); inverter_lcd_flush(&l);
    { int r[] = {68,69,70,67,66,64,65}; CK(seg(r) == 0x40); }
    k = ch[0].nc; inverter_lcd_leds(&l, 1, 0); CK(ch[0].cmd[k & 63] == 9 && ch[0].cmd[(k + 1) & 63] == 0x80);
    inverter_lcd_backlight(&l, 0); CK(bl == 0);
    /* color: digit 0 on chip 1, digit 9 on chip 2 */
    two = 1; ch[0].cs = ch[1].cs = 1; inverter_lcd_init(&l, INVERTER_LCD_COLOR, pin, wait_us);
    inverter_lcd_text(&l, 0, "2"); inverter_lcd_text(&l, 9, "5"); inverter_lcd_point(&l, 9);
    us = 0; inverter_lcd_flush(&l); CK(us < 3000);
    { int a[] = {3,7,5,0,1,2,6}, b[] = {184,180,182,187,186,185,181}; CK(seg(a) == 0x5B && seg(b) == 0x6D && ram(183)); }
    inverter_lcd_text(&l, 18, "123"); inverter_lcd_point(&l, 40);      /* stays inside */
#define P(n) printf("%d " #n "\n", n);
    if (argc > 1) {
        P(MONO_WP)P(MONO_AC)P(MONO_PV)P(MONO_INV)P(MONO_INPUT)P(MONO_BATT_L)P(MONO_TEMP)P(MONO_K_L)P(MONO_HZ_L)P(MONO_W_L)P(MONO_A_L)P(MONO_V_L)
        P(MONO_PCT_L)P(MONO_HOUR)P(MONO_MIN)P(MONO_DEG)P(MONO_C)P(MONO_POINT_M)P(MONO_FRAME)P(MONO_WARN)P(MONO_ERROR)P(MONO_WRENCH)P(MONO_CLOCK)
        P(MONO_OUTPUT)P(MONO_BATT_R)P(MONO_LOAD)P(MONO_K)P(MONO_HZ)P(MONO_W)P(MONO_A)P(MONO_V)P(MONO_PCT)P(MONO_OVERLOAD)P(MONO_MUTE)P(MONO_BYPASS)
        P(MONO_LINE)P(MONO_LOAD_BOX)P(MONO_LAMP)P(MONO_TO_LAMP)P(MONO_P)P(MONO_LOAD_1)P(MONO_LOAD_2)P(MONO_LOAD_3)P(MONO_LOAD_4)P(MONO_LI)P(MONO_SLA)
        P(MONO_DCAC)P(MONO_TO_BYPASS)P(MONO_BAT_OUT)P(MONO_BAT_IN)P(MONO_BUS_LINK)P(MONO_ECO)P(MONO_CHARGING)P(MONO_BATTERY)P(MONO_ACDC)
        P(MONO_FROM_PV)P(MONO_BAT_1)P(MONO_BAT_2)P(MONO_BAT_3)P(MONO_BAT_4)P(MONO_GRID)P(MONO_WIND)P(MONO_FROM_GRID)P(MONO_FROM_WIND)P(MONO_PANEL)
        P(MONO_PANEL_1)P(MONO_PANEL_2)P(MONO_PANEL_3)
        P(COLOR_GRID)P(COLOR_TL_A)P(COLOR_TL_HZ)P(COLOR_TL_V)P(COLOR_TL_KW)P(COLOR_GRID_BYPASS)P(COLOR_TM_C)P(COLOR_TM_HZ)P(COLOR_TM_A)P(COLOR_TM_V)
        P(COLOR_BYPASS_LOAD)P(COLOR_TR_PCT)P(COLOR_TR_VA)P(COLOR_TR_W)P(COLOR_TR_K)P(COLOR_BAT_LOAD)P(COLOR_HOME)P(COLOR_OVERLOAD)P(COLOR_WIFI)
        P(COLOR_INVERTER)P(COLOR_INV_BAT)P(COLOR_INV_WINDOW)P(COLOR_INV_AC)P(COLOR_CHG)P(COLOR_FAULT)P(COLOR_ALARM)P(COLOR_SETTINGS)P(COLOR_MUTE)P(COLOR_SAD)
        P(COLOR_ERROR)P(COLOR_LI)P(COLOR_BM_V)P(COLOR_BM_PCT)P(COLOR_BM_A)P(COLOR_BL_H)P(COLOR_BL_KW)P(COLOR_BL_V)P(COLOR_BL_A)P(COLOR_BL_C)P(COLOR_BAT_INV)
        P(COLOR_BATTERY)P(COLOR_AC_BYPASS)P(COLOR_GRID_INV)P(COLOR_PV_INV)P(COLOR_PV)
        return bad != 0;
    }
    printf(bad ? "%d FAILED\n" : "test_driver: all passed\n", bad);
    return bad != 0;
}
