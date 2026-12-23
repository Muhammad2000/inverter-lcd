# The two SUNON screens: how to drive them from any MCU

- C driver: `src/sunon_lcd.c`, `src/sunon_lcd.h` (C99, no floats, no heap).
- Virtual screens: open `docs/index.html` in a browser (works offline).
- Real picture of the mono screen, all on: `docs/mono-all-on.jpg`.
- The names Mono and Color are ours. Mono is white on blue. The colors of the other one are printed on the glass: software switches each part on or off, it cannot change a color.

Marks: **measured** on our boards, **read** in stock firmware or drawings, **inferred**, **open**.

## 1. Which screen is which

| | Mono | Color |
|---|---|---|
| Found on | SUNON PRO (measured), E-SUN (read) | SUNON ULTRA (measured) |
| LCD chips | one HT1621 | two HT1621 |
| Pixels | 128 | 200: 0-99 on chip 1, 100-199 on chip 2 |
| Digits | 8 (3 + 2 + 3) | 19 (3 + 3 + 3 + 4 + 3 + 3) |
| Connector pin 3 | backlight, high = on | chip select of chip 2 |
| Backlight | pin 3 | commands to chip 2: on 0x09 and 0x88, off 0x08 and 0x80 |

The screen cannot be read back (no RD line), so an MCU cannot detect which one is fitted.

## 2. Connector (10 pins, 2 rows)

CN5 on ULTRA and PRO, CN3 on E-SUN, CON1 on the PRO screen board. Read from the three control board drawings, all the same.

| Pin | Signal | Direction | | Pin | Signal | Direction |
|---|---|---|---|---|---|---|
| 1 | DATA | MCU to screen | | 2 | WR (clock) | MCU to screen |
| 3 | BACKLIGHT / CS2 | MCU to screen | | 4 | CS (chip 1) | MCU to screen |
| 5 | GND | | | 6 | ESC key | screen to MCU |
| 7 | +5 V | supply | | 8 | UP key | screen to MCU |
| 9 | DOWN key | screen to MCU | | 10 | ENTER key | screen to MCU |

UP and DOWN: names as in the drawing. On the real keypad they are swapped (measured on ULTRA: UP arrives on GPIO52, the DOWN net).

### Levels: this is a 5 V interface
- **Outputs to the screen:** the control board buffers all four lines with a 14081 AND gate supplied from +5 V, then 510 Ohm to 1 kOhm in series (read). With a 3.3 V MCU use a 5 V buffer that accepts 3.3 V inputs, such as 74HCT125 or 74AHCT125. A 5 V MCU can connect directly, through about 510 Ohm.
- **Keys:** a pressed key gives about 5 V, released is open (inferred from the divider and the reading). **Never connect a key line straight to a 3.3 V MCU.** Copy the control board: 2 kOhm in series, 3.6 kOhm (3 kOhm on E-SUN) to GND and 10 nF at the MCU. Pressed is then about 3.2 V (measured 3.19 V), released 0 V. Debounce 30 ms.
- Supply current: open (not measured).

### Safety
On a live inverter the control ground, and so this whole screen, rides on the output neutral. For work with another MCU take the screen off the inverter and feed it from an isolated 5 V bench supply. Never connect USB, a scope or a laptop to a screen that is still connected to a live inverter.

## 3. Bus

Three wires, MCU to screen only. Idle: CS, WR and DATA high.

1. CS low.
2. For each bit: WR low, set DATA, wait, WR high (the chip takes the bit on this rising edge), wait.
3. CS high.

- Our half period is 4 us, about 125 kHz (measured, works). Datasheet limit of the clock: 300 kHz at 5 V, 150 kHz at 3 V.
- Before the first command keep CS high for 500 us. With a shorter time chip 1 of the color screen missed its first command, and segments a and b stayed dark (measured).

### Command: 12 bits
`100` + 8 command bits, top bit first + one spare bit (0).
Example 0x29: `100 00101001 0`.

### Pixel data
`101` + 6 address bits (top bit first) + data, 4 bits per address, bit D0 first. The address counts up by itself, so one frame carries everything from address 0:

    101 000000  p0 p1 p2 p3  p4 p5 p6 p7  ...

So pixel n of a chip = address n / 4, bit n % 4, and pixels simply go out in number order. Mono: 128 pixels. Color: 100 pixels to chip 1 (CS), then 100 to chip 2 (CS2), each frame from address 0; pixel 100 is the first of chip 2.

## 4. Start-up

Send these commands, then a frame:

| Command | Meaning | Mono | Color chip 1 | Color chip 2 |
|---|---|---|---|---|
| 0x29 | 4 commons, 1/3 bias | yes | yes | yes |
| 0x18 | internal oscillator | yes | yes | yes |
| 0x05 | chip watchdog off | yes | yes | yes |
| 0x04 | chip timer off | yes | yes | yes |
| 0x01 | oscillator on | yes | yes | yes |
| 0x03 | display on | yes | yes | yes |
| 0x07 | chip watchdog on, needed by the IRQ output | yes | no | yes |
| 0x09 / 0x08 | BZ output on / off | AC/INV LED | no | backlight |
| 0x88 / 0x80 | IRQ output on / off | charge LED | no | backlight |

Command values: read in the stock images. Meanings: HT1621 command set.
Repeat the commands every 2 s or so (we do) and send the frame at least every 100 ms: electrical noise can disturb the chip and nothing can be read back.

### LEDs on the mono screen board
The 10-pin connector carries no LED line; the LED signals come from the LCD chip.
- **Red, fault:** pixel 56. Stock E-SUN firmware switches exactly this pixel for a fault (read). In the film of the PRO screen the red LED was on with pixels 56, 57, 58 or 59 and off with every other one, also with patterns of many pixels (measured). So triangle, ERROR, wrench and clock always bring the red LED along.
- **Green, AC/INV:** 0x09 on, 0x08 off. **Green, charge:** 0x88 on, 0x80 off, after 0x07. Read in the stock firmware; which of the two green LEDs is which is inferred. Our test menu does not send 0x07 on this screen, which explains why one green LED stays dark (inferred).

The color screen has FAULT, CHG and INV/AC as pixels 95, 94, 93.

## 5. Digits

Segments: a top, b upper right, c lower right, d bottom, e lower left, f upper left, g middle. Pixel = base + offset.

    font (bit 0 = a ... bit 6 = g)
    0-9: 3F 06 5B 4F 66 6D 7D 07 7F 6F
    A 77  b 7C  C 39  d 5E  E 79  F 71  H 76  L 38  n 54  o 5C  P 73  r 50  t 78  U 3E  - 40

### Mono
Offsets a-g: **4 5 6 3 2 0 1**

| Digit | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Place | left 1 | left 2 | left 3 | middle 1 | middle 2 | right 1 | right 2 | right 3 |
| Base | 8 | 16 | 24 | 40 | 48 | 64 | 72 | 80 |
| Point after it | 15 | 23 | none | 47 | none | 71 | 79 | none |

Base + 7 of digits 2, 4 and 7 is not a point: 31 = Hz, 55 = frame, 87 = Hz.

### Color
Offsets a-g: digits 0-8 **3 7 5 0 1 2 6**, digits 9-18 **4 0 2 7 6 5 1**

| Group | Digits | Bases | Points |
|---|---|---|---|
| top left | 0-2 | 0 8 16 | 4 12 - |
| top middle | 3-5 | 28 36 44 | 32 40 - |
| top right | 6-8 | 56 64 72 | 60 68 - |
| bottom left | 9-12 | 180 172 164 156 | 183 175 167 - |
| bottom middle | 13-15 | 144 136 128 | 147 139 - |
| bottom right | 16-18 | 116 108 100 | 119 111 - |

## 6. Worked example (mono screen)
Digit "2" at right 1: font 5B = a b d e g. Base 64, so pixels 68 69 67 66 65. Add V (90) and the point (71).
Frame bytes (pixel n = bit n % 8 of byte n / 8): byte 8 = BE, byte 11 = 04, all others 00. Paste
`00 00 00 00 00 00 00 00 BE 00 00 04 00 00 00 00` into `docs/index.html` to see it.

## 7. Using the C driver

```c
#include "sunon_lcd.h"

static void pin(uint_least8_t line, uint_least8_t level)
{
    static const int io[] = { 2, 3, 4, 5 };      /* DATA, WR, CS, connector pin 3 */
    digitalWrite(io[line], level);
}
static void wait_us(uint16_t us) { delayMicroseconds(us); }

sunon_lcd_t lcd;
/* once, after the four pins are outputs: */
sunon_lcd_init(&lcd, SUNON_LCD_MONO, pin, wait_us);     /* or SUNON_LCD_COLOR */
/* every 100 ms: */
sunon_lcd_clear(&lcd);
sunon_lcd_text(&lcd, 0, "bAt");
sunon_lcd_num(&lcd, 5, 3, 253, 1);                       /* 25.3 */
sunon_lcd_pixel(&lcd, MONO_V, 1);
sunon_lcd_flush(&lcd);
/* every 2 s: */
sunon_lcd_setup(&lcd);
```
On another MCU only `pin` and `wait_us` change.

### Arduino and ESP32
This repository is an Arduino library. Download it as a zip, then Arduino IDE: Sketch, Include Library, Add .ZIP Library, and File, Examples, SunonLCD, SunonScreen. Choose the screen in the line `#define SCREEN`.

| Connector pin | ESP32 GPIO | Uno / Nano pin | Between them |
|---|---|---|---|
| 1 DATA | 23 | 2 | ESP32: 74HCT125 at 5 V. Uno: 510 Ohm |
| 2 WR | 18 | 3 | same |
| 4 CS | 19 | 4 | same |
| 3 backlight / CS2 | 21 | 5 | same |
| 8 UP | 33 | 6 | ESP32: 2k in series, 3.6k to GND. Uno: 10k to GND |
| 9 DOWN | 25 | 7 | same |
| 10 ENTER | 26 | 8 | same |
| 6 ESC | 32 | 9 | same |
| 5 GND | GND | GND | join |
| 7 +5 V | 5 V supply | 5 V supply | not from a GPIO, not 3.3 V |

74HCT125: pin 14 to +5 V, pin 7 to GND, the four enable pins (1, 4, 10, 13) to GND.

## 8. What was tested
- PC test `test/test_driver.c`: model HT1621 chips listen to the driver's pins; start commands, every pixel of both screens, digits, points and LEDs land where they should. `test/check_page.js`: names and numbers of the web page equal the driver's.
- The pixel maps and the bus were seen working on both real screens with our test firmware.
- **Not done:** this driver file itself has not run on a real screen or another MCU, and the charge LED (0x07 with 0x88) has not been seen lit.
- The Arduino sketch has not run on a real Arduino or ESP32.
- Color screen drawing in the web page: laid out straight by hand, positions approximate. Pixels 90, 91, 124, 188-191, 194, 195 light nothing visible.

## 9. Pixel tables

### Mono screen (all seen lit; 31-34, 60-63, 87-91 also read from the E-SUN image)

| Pixel | Name in `sunon_lcd.h` | Meaning |
|---|---|---|
| 0 | MONO_WP | WP |
| 1 | MONO_AC | AC |
| 2 | MONO_PV | PV |
| 3 | MONO_INV | INV |
| 4 | MONO_INPUT | INPUT |
| 5 | MONO_BATT_L | BATT, left |
| 6 | MONO_TEMP | TEMP |
| 7 | MONO_K_L | k, left |
| 31 | MONO_HZ_L | Hz, left |
| 32 | MONO_W_L | W, left |
| 33 | MONO_A_L | A, left |
| 34 | MONO_V_L | V, left |
| 35 | MONO_PCT_L | %, left |
| 36 | MONO_HOUR | H |
| 37 | MONO_MIN | M |
| 38 | MONO_DEG | degree sign |
| 39 | MONO_C | C |
| 47 | MONO_POINT_M | point, middle |
| 55 | MONO_FRAME | frame around the middle |
| 56 | MONO_WARN | warning triangle + red LED |
| 57 | MONO_ERROR | ERROR + red LED |
| 58 | MONO_WRENCH | wrench + red LED |
| 59 | MONO_CLOCK | clock + red LED |
| 60 | MONO_OUTPUT | OUTPUT |
| 61 | MONO_BATT_R | BATT, right |
| 62 | MONO_LOAD | LOAD |
| 63 | MONO_K | k, right |
| 87 | MONO_HZ | Hz, right |
| 88 | MONO_W | W, right |
| 89 | MONO_A | A, right |
| 90 | MONO_V | V, right |
| 91 | MONO_PCT | %, right |
| 92 | MONO_OVERLOAD | OVERLOAD |
| 93 | MONO_MUTE | mute |
| 94 | MONO_BYPASS | BYPASS |
| 95 | MONO_LINE | separator lines |
| 96 | MONO_LOAD_BOX | load scale 25-100% |
| 97 | MONO_LAMP | lamp (load) |
| 98 | MONO_TO_LAMP | arrow inverter to lamp |
| 99 | MONO_P | P |
| 100 | MONO_LOAD_1 | load bar 1, lowest |
| 101 | MONO_LOAD_2 | load bar 2 |
| 102 | MONO_LOAD_3 | load bar 3 |
| 103 | MONO_LOAD_4 | load bar 4 |
| 104 | MONO_LI | Li |
| 105 | MONO_SLA | SLA |
| 106 | MONO_DCAC | inverter DC/AC |
| 107 | MONO_TO_BYPASS | bypass line grid to lamp |
| 108 | MONO_BAT_OUT | arrow battery to inverter |
| 109 | MONO_BAT_IN | arrow charger to battery |
| 110 | MONO_BUS_LINK | arrow charger to inverter |
| 111 | MONO_ECO | ECO |
| 112 | MONO_CHARGING | CHARGING |
| 113 | MONO_BATTERY | battery |
| 114 | MONO_ACDC | charger AC/DC |
| 115 | MONO_FROM_PV | arrow PV to charger |
| 116 | MONO_BAT_1 | battery bar 1, lowest |
| 117 | MONO_BAT_2 | battery bar 2 |
| 118 | MONO_BAT_3 | battery bar 3 |
| 119 | MONO_BAT_4 | battery bar 4 |
| 120 | MONO_GRID | grid |
| 121 | MONO_WIND | wind turbine |
| 122 | MONO_FROM_GRID | arrow grid to charger |
| 123 | MONO_FROM_WIND | arrow wind to charger |
| 124 | MONO_PANEL | solar panel |
| 125 | MONO_PANEL_1 | panel cells, top |
| 126 | MONO_PANEL_2 | panel cells, middle |
| 127 | MONO_PANEL_3 | panel cells, bottom |

### Color screen (measured with item 60 on ULTRA)

| Pixel | Name in `sunon_lcd.h` | Meaning |
|---|---|---|
| 20 | COLOR_GRID | grid |
| 24 | COLOR_TL_A | A, top left |
| 25 | COLOR_TL_HZ | Hz, top left |
| 26 | COLOR_TL_V | V, top left |
| 27 | COLOR_TL_KW | KW, top left |
| 48 | COLOR_GRID_BYPASS | line grid to bypass |
| 52 | COLOR_TM_C | C, top middle |
| 53 | COLOR_TM_HZ | Hz, top middle |
| 54 | COLOR_TM_A | A, top middle |
| 55 | COLOR_TM_V | V, top middle |
| 76 | COLOR_BYPASS_LOAD | line bypass to load |
| 80 | COLOR_TR_PCT | %, top right |
| 81 | COLOR_TR_VA | VA, top right |
| 82 | COLOR_TR_W | W, top right |
| 83 | COLOR_TR_K | K, top right |
| 84 | COLOR_BAT_LOAD | line battery to load |
| 85 | COLOR_HOME | home (load) |
| 86 | COLOR_OVERLOAD | OVER LOAD |
| 87 | COLOR_WIFI | wifi |
| 88 | COLOR_INVERTER | inverter |
| 89 | COLOR_INV_BAT | line inverter to battery |
| 92 | COLOR_INV_WINDOW | window in the inverter |
| 93 | COLOR_INV_AC | INV/AC |
| 94 | COLOR_CHG | CHG |
| 95 | COLOR_FAULT | FAULT |
| 96 | COLOR_ALARM | alarm |
| 97 | COLOR_SETTINGS | settings |
| 98 | COLOR_MUTE | mute |
| 99 | COLOR_SAD | sad face |
| 103 | COLOR_ERROR | ERROR |
| 125 | COLOR_LI | LI |
| 126 | COLOR_BM_V | V, bottom middle |
| 127 | COLOR_BM_PCT | %, bottom middle |
| 131 | COLOR_BM_A | A, bottom middle |
| 152 | COLOR_BL_H | h, bottom left |
| 153 | COLOR_BL_KW | KW, bottom left |
| 154 | COLOR_BL_V | V, bottom left |
| 155 | COLOR_BL_A | A, bottom left |
| 159 | COLOR_BL_C | C, bottom left |
| 192 | COLOR_BAT_INV | line battery to inverter |
| 193 | COLOR_BATTERY | battery |
| 196 | COLOR_AC_BYPASS | AC BYPASS |
| 197 | COLOR_GRID_INV | line grid to inverter |
| 198 | COLOR_PV_INV | line PV to inverter |
| 199 | COLOR_PV | solar |

