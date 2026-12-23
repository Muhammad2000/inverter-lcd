/* The shortest useful sketch: "bAt" and 25.3 V on the Mono screen.
 * Wiring and 5 V warnings: see the README. No keys are used here.          */
#include <inverter_lcd.h>

/* DATA, WR, CS, connector pin 3 (backlight) */
#ifdef ESP32
static const uint8_t OUT_PIN[4] = { 23, 18, 19, 21 };
#else
static const uint8_t OUT_PIN[4] = { 2, 3, 4, 5 };
#endif

inverter_lcd_t lcd;

static void lcdPin(uint_least8_t line, uint_least8_t level) { digitalWrite(OUT_PIN[line], level); }
static void lcdWait(uint16_t us) { delayMicroseconds(us); }

void setup()
{
    for (uint8_t i = 0; i < 4; i++) pinMode(OUT_PIN[i], OUTPUT);
    inverter_lcd_init(&lcd, INVERTER_LCD_MONO, lcdPin, lcdWait);

    inverter_lcd_text(&lcd, 0, "bAt");             /* left digits            */
    inverter_lcd_num(&lcd, 5, 3, 253, 1);          /* right digits: 25.3     */
    inverter_lcd_pixel(&lcd, MONO_V, 1);           /* the V beside them      */
    inverter_lcd_pixel(&lcd, MONO_BATTERY, 1);
}

void loop()
{
    inverter_lcd_setup(&lcd);                      /* repairs a disturbed screen */
    inverter_lcd_flush(&lcd);
    delay(1000);
}
