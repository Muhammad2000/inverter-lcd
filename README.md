# SunonLCD

Use the LCD screens of SUNON solar inverters with an Arduino, an ESP32 or any other microcontroller.

| **Mono** (SUNON PRO, E-SUN) | **Color** (SUNON ULTRA) |
|---|---|
| ![Mono screen](docs/mono.png) | ![Color screen](docs/color.png) |
| 8 digits, 128 pixels, white on blue | 19 digits, 200 pixels, colors printed on the glass |

- **Driver:** plain C, no heap, no floats: [`src/`](src)
- **Protocol guide:** connector, voltages, bus, start-up and every pixel: [`docs/protocol.md`](docs/protocol.md)
- **Virtual screens:** download [`docs/index.html`](docs/index.html) and open it. Click icons, type digits, copy the bytes.

## Before you connect anything
- **Take the screen off the inverter.** On a live inverter its ground is tied to the AC output neutral. Use an isolated 5 V supply.
- **It is a 5 V part.** An ESP32 or other 3.3 V chip needs a 74HCT125 on the outputs and a 2k / 3.6k divider on every key. Without the divider a key press can damage it.

## Wiring

| Screen pin | Signal | ESP32 | Uno / Nano |
|---|---|---|---|
| 1 | DATA | 23 | 2 |
| 2 | WR | 18 | 3 |
| 3 | backlight (Mono) / CS2 (Color) | 21 | 5 |
| 4 | CS | 19 | 4 |
| 5 | GND | GND | GND |
| 6 | ESC | 32 | 9 |
| 7 | +5 V | 5 V supply | 5 V supply |
| 8 | UP | 33 | 6 |
| 9 | DOWN | 25 | 7 |
| 10 | ENTER | 26 | 8 |

Resistors and buffer: [guide, Arduino and ESP32](docs/protocol.md#arduino-and-esp32).

## Arduino
Download this repository as a zip. Arduino IDE: *Sketch > Include Library > Add .ZIP Library*, then *File > Examples > SunonLCD > SunonScreen*. Pick the screen in `#define SCREEN`.

```c
sunon_lcd_init(&lcd, SUNON_LCD_MONO, pin, wait_us);   // or SUNON_LCD_COLOR
sunon_lcd_text(&lcd, 0, "bAt");
sunon_lcd_num(&lcd, 5, 3, 253, 1);                    // 25.3
sunon_lcd_pixel(&lcd, MONO_V, 1);
sunon_lcd_flush(&lcd);
```
On another microcontroller write `pin` and `wait_us` yourself; nothing else changes.

## Status
The pixel maps and the bus were checked on both real screens with separate test firmware. This driver passes tests against simulated LCD chips, but **has not yet run on a real screen**.

Not affiliated with SUNON.
