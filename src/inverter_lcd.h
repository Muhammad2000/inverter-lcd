/* Driver for two solar inverter LCD screens, for any MCU with a C99 compiler.
 * Guide, wiring and pixel tables: docs/protocol.md. No heap, no floats.
 *
 *   static void pin(uint_least8_t line, uint_least8_t level) { ... set a GPIO ... }
 *   static void wait_us(uint16_t us)             { ... }
 *   inverter_lcd_t lcd;
 *   inverter_lcd_init(&lcd, INVERTER_LCD_MONO, pin, wait_us);
 *   inverter_lcd_text(&lcd, 0, "bAt");
 *   inverter_lcd_num(&lcd, 5, 3, 253, 1);             // 25.3
 *   inverter_lcd_pixel(&lcd, MONO_V, 1);
 *   inverter_lcd_flush(&lcd);                                               */
#ifndef INVERTER_LCD_H
#define INVERTER_LCD_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

enum { INVERTER_LCD_MONO, INVERTER_LCD_COLOR };   /* 1 chip, 128 px / 2 chips, 200 px */
/* Lines of the 10-pin connector. Pin 3 = backlight (mono) or second chip
 * select (color).                                                         */
enum { LCD_LINE_DATA, LCD_LINE_WR, LCD_LINE_CS, LCD_LINE_PIN3 };

typedef struct {
    void (*pin)(uint_least8_t line, uint_least8_t level);
    void (*wait_us)(uint16_t us);
    uint_least8_t type, leds;
    uint_least8_t px[25];                          /* pixel n = bit n%8 of px[n/8] */
} inverter_lcd_t;

void inverter_lcd_init(inverter_lcd_t *l, uint_least8_t type,
                    void (*pin)(uint_least8_t, uint_least8_t), void (*wait_us)(uint16_t));
void inverter_lcd_setup(inverter_lcd_t *l);        /* commands again; call every few seconds */
void inverter_lcd_clear(inverter_lcd_t *l);        /* memory only */
void inverter_lcd_pixel(inverter_lcd_t *l, uint_least8_t n, uint_least8_t on);
/* Digits. Mono: 0-2 left, 3-4 middle, 5-7 right. Color: 0-2 top left, 3-5 top
 * middle, 6-8 top right, 9-12 bottom left, 13-15 bottom middle, 16-18 right. */
void inverter_lcd_text(inverter_lcd_t *l, uint_least8_t digit, const char *s);
void inverter_lcd_point(inverter_lcd_t *l, uint_least8_t digit);     /* point after the digit, if it has one */
void inverter_lcd_num(inverter_lcd_t *l, uint_least8_t digit, uint_least8_t width, int32_t v, uint_least8_t decimals);
void inverter_lcd_flush(inverter_lcd_t *l);        /* sends all pixels, about 1.2 ms per 128 */
void inverter_lcd_backlight(inverter_lcd_t *l, uint_least8_t on);
/* Mono screen only: green LEDs. The red one is pixel MONO_WARN.            */
void inverter_lcd_leds(inverter_lcd_t *l, uint_least8_t ac_inv, uint_least8_t charge);

/* Mono screen pixels (all seen lit on a real screen; digits: see the guide) */
enum { MONO_WP, MONO_AC, MONO_PV, MONO_INV, MONO_INPUT, MONO_BATT_L, MONO_TEMP, MONO_K_L,
       MONO_HZ_L = 31, MONO_W_L, MONO_A_L, MONO_V_L, MONO_PCT_L, MONO_HOUR, MONO_MIN, MONO_DEG, MONO_C,
       MONO_POINT_M = 47, MONO_FRAME = 55, MONO_WARN, MONO_ERROR, MONO_WRENCH, MONO_CLOCK,
       MONO_OUTPUT, MONO_BATT_R, MONO_LOAD, MONO_K, MONO_HZ = 87, MONO_W, MONO_A, MONO_V, MONO_PCT,
       MONO_OVERLOAD, MONO_MUTE, MONO_BYPASS, MONO_LINE, MONO_LOAD_BOX, MONO_LAMP, MONO_TO_LAMP, MONO_P,
       MONO_LOAD_1, MONO_LOAD_2, MONO_LOAD_3, MONO_LOAD_4, MONO_LI, MONO_SLA, MONO_DCAC, MONO_TO_BYPASS,
       MONO_BAT_OUT, MONO_BAT_IN, MONO_BUS_LINK, MONO_ECO, MONO_CHARGING, MONO_BATTERY, MONO_ACDC,
       MONO_FROM_PV, MONO_BAT_1, MONO_BAT_2, MONO_BAT_3, MONO_BAT_4, MONO_GRID, MONO_WIND, MONO_FROM_GRID,
       MONO_FROM_WIND, MONO_PANEL, MONO_PANEL_1, MONO_PANEL_2, MONO_PANEL_3 };

/* Color screen pixels (seen lit on a real screen) */
enum { COLOR_GRID = 20, COLOR_TL_A = 24, COLOR_TL_HZ, COLOR_TL_V, COLOR_TL_KW, COLOR_GRID_BYPASS = 48,
       COLOR_TM_C = 52, COLOR_TM_HZ, COLOR_TM_A, COLOR_TM_V, COLOR_BYPASS_LOAD = 76,
       COLOR_TR_PCT = 80, COLOR_TR_VA, COLOR_TR_W, COLOR_TR_K, COLOR_BAT_LOAD, COLOR_HOME, COLOR_OVERLOAD,
       COLOR_WIFI, COLOR_INVERTER, COLOR_INV_BAT, COLOR_INV_WINDOW = 92, COLOR_INV_AC, COLOR_CHG, COLOR_FAULT,
       COLOR_ALARM, COLOR_SETTINGS, COLOR_MUTE, COLOR_SAD, COLOR_ERROR = 103, COLOR_LI = 125, COLOR_BM_V, COLOR_BM_PCT,
       COLOR_BM_A = 131, COLOR_BL_H = 152, COLOR_BL_KW, COLOR_BL_V, COLOR_BL_A, COLOR_BL_C = 159,
       COLOR_BAT_INV = 192, COLOR_BATTERY, COLOR_AC_BYPASS = 196, COLOR_GRID_INV, COLOR_PV_INV, COLOR_PV };
#ifdef __cplusplus
}
#endif
#endif
