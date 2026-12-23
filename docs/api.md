# API reference

Header: [`src/inverter_lcd.h`](../src/inverter_lcd.h). Everything works on a picture in memory; only `flush`, `setup`, `init`, `backlight` and `leds` talk to the screen.

## Two functions you provide

```c
void pin(uint_least8_t line, uint_least8_t level);   /* set one output */
void wait_us(uint16_t us);                           /* wait at least this long */
```

| `line` | Connector pin | Signal |
|---|---|---|
| `LCD_LINE_DATA` (0) | 1 | DATA |
| `LCD_LINE_WR` (1) | 2 | WR, clock |
| `LCD_LINE_CS` (2) | 4 | CS |
| `LCD_LINE_PIN3` (3) | 3 | backlight (Mono), CS of chip 2 (Color) |

## Functions

| Function | What it does |
|---|---|
| `inverter_lcd_init(l, type, pin, wait_us)` | Starts the screen, blank, backlight on. `type` is `INVERTER_LCD_MONO` or `INVERTER_LCD_COLOR`. The four pins must already be outputs. |
| `inverter_lcd_setup(l)` | Sends the start commands again without touching the picture. Call every few seconds: noise can disturb the chip, and it cannot be read back. |
| `inverter_lcd_clear(l)` | Clears the picture in memory. |
| `inverter_lcd_pixel(l, n, on)` | Switches one pixel. Use the `MONO_...` and `COLOR_...` names. Numbers outside the screen are ignored. |
| `inverter_lcd_text(l, digit, s)` | Writes text from this digit on. It continues into the next group and stops at the last digit. |
| `inverter_lcd_num(l, digit, width, v, decimals)` | Writes a whole number, right aligned. `v = 253, decimals = 1` shows `25.3`. Shows dashes if it does not fit. |
| `inverter_lcd_point(l, digit)` | Point after a digit, if the glass has one there. |
| `inverter_lcd_flush(l)` | Sends the picture. Waits add up to about 1.1 ms (Mono) or 1.8 ms (Color), plus the time of your `pin` function. |
| `inverter_lcd_backlight(l, on)` | Backlight. |
| `inverter_lcd_leds(l, ac_inv, charge)` | The two green LEDs, Mono only. The red LED follows pixels `MONO_WARN`, `MONO_ERROR`, `MONO_WRENCH`, `MONO_CLOCK`. |

`text` and `num` replace the segments of a digit but do not clear an old point. Start each picture with `clear`.

## Digits

| Mono | Digits | Color | Digits |
|---|---|---|---|
| left | 0-2 | top left | 0-2 |
| middle | 3-4 | top middle | 3-5 |
| right | 5-7 | top right | 6-8 |
| | | bottom left | 9-12 |
| | | bottom middle | 13-15 |
| | | bottom right | 16-18 |

Points exist only between the digits of a group, and not in the Mono screen's second middle digit. Full list: [protocol guide](protocol.md#5-digits).

## Characters
`0-9 A b C c d E F G H h I i J L n O o P q r S t U u Y - _` and space. Anything else is blank. Seven segments cannot show K, M, V, W, X or Z.

## Rules
- Not safe to call from an interrupt and the main loop at the same time.
- No heap. One `inverter_lcd_t` is 31 bytes on an Uno.
- Several screens: one `inverter_lcd_t` and one `pin` function each.
