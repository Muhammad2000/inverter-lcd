/* Inverter screen on an Arduino or ESP32: shows a number, UP and DOWN
 * change it, ENTER plays all pixels one by one, ESC goes back.
 *
 * THE SCREEN IS A 5 V PART AND MUST BE OFF THE INVERTER (isolated 5 V supply).
 * ESP32: outputs through a 74HCT125 fed from 5 V. Every key through a divider,
 *        key - 2k - pin - 3.6k - GND. Without the divider a key damages the ESP32.
 * Uno/Nano/Mega (5 V): direct, 510 Ohm in each output; each key pin 10k to GND.
 * Join the grounds. Connector and pixel tables: docs/protocol.md      */
#include <inverter_lcd.h>

#define SCREEN INVERTER_LCD_MONO            /* or INVERTER_LCD_COLOR */

/* Connector pins:                  1 DATA  2 WR  4 CS  3 backlight or CS2 */
#ifdef ESP32
static const uint8_t OUT_PIN[4] = { 23,     18,   19,   21 };
static const uint8_t KEY_PIN[4] = { 33, 25, 26, 32 };      /* 8 UP, 9 DOWN, 10 ENTER, 6 ESC */
#else
static const uint8_t OUT_PIN[4] = { 2,      3,    4,    5 };
static const uint8_t KEY_PIN[4] = { 6, 7, 8, 9 };
#endif
/* If UP and DOWN work the wrong way round (ULTRA keypad), swap the first two. */

inverter_lcd_t lcd;
static long value = 253;                  /* 25.3 */
static int film = -1;                     /* pixel being shown, -1 = normal */

static void lcdPin(uint_least8_t line, uint_least8_t level) { digitalWrite(OUT_PIN[line], level); }
static void lcdWait(uint16_t us) { delayMicroseconds(us); }

/* returns 1 << key once per press */
static uint8_t readKeys()
{
    static uint8_t raw, stable, count;
    uint8_t now = 0, hit = 0;
    for (uint8_t i = 0; i < 4; i++) if (digitalRead(KEY_PIN[i])) now |= 1 << i;
    if (now != raw) { raw = now; count = 0; }
    else if (count < 3 && ++count == 3) { hit = raw & ~stable; stable = raw; }
    return hit;
}

static void draw()
{
    inverter_lcd_clear(&lcd);
    if (film >= 0) {
        inverter_lcd_pixel(&lcd, film, 1);
    } else if (SCREEN == INVERTER_LCD_MONO) {
        inverter_lcd_text(&lcd, 0, "bAt");
        inverter_lcd_num(&lcd, 3, 2, 1, 0);
        inverter_lcd_num(&lcd, 5, 3, value, 1);
        inverter_lcd_pixel(&lcd, MONO_BATT_R, 1);
        inverter_lcd_pixel(&lcd, MONO_V, 1);
        inverter_lcd_pixel(&lcd, MONO_BATTERY, 1);
    } else {
        inverter_lcd_text(&lcd, 9, "bAtt");
        inverter_lcd_num(&lcd, 13, 3, value, 1);
        inverter_lcd_pixel(&lcd, COLOR_BM_V, 1);
        inverter_lcd_pixel(&lcd, COLOR_BATTERY, 1);
    }
    inverter_lcd_flush(&lcd);
}

void setup()
{
    Serial.begin(115200);
    for (uint8_t i = 0; i < 4; i++) { pinMode(OUT_PIN[i], OUTPUT); pinMode(KEY_PIN[i], INPUT); }
    inverter_lcd_init(&lcd, SCREEN, lcdPin, lcdWait);
    draw();
}

void loop()
{
    static unsigned long t10, tDraw, tSetup, tFilm;
    unsigned long now = millis();
    if (now - t10 >= 10) {
        t10 = now;
        uint8_t k = readKeys();
        if (k & 1) value = value < 999 ? value + 1 : 999;
        if (k & 2) value = value > 0 ? value - 1 : 0;
        if (k & 4) { film = 0; tFilm = now; }
        if (k & 8) film = -1;
        if (k) { Serial.print("keys "); Serial.println(k); }
    }
    if (film >= 0 && now - tFilm >= 700) {
        tFilm = now;
        if (++film >= (SCREEN == INVERTER_LCD_MONO ? 128 : 200)) film = -1;
        Serial.print("pixel "); Serial.println(film);
    }
    if (now - tSetup >= 2000) { tSetup = now; inverter_lcd_setup(&lcd); }
    if (now - tDraw >= 100)   { tDraw = now; draw(); }
}
