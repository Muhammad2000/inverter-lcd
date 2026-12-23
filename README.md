# inverter-lcd

[![test](https://github.com/Muhammad2000/inverter-lcd/actions/workflows/test.yml/badge.svg)](https://github.com/Muhammad2000/inverter-lcd/actions/workflows/test.yml)
[![release](https://img.shields.io/github/v/release/Muhammad2000/inverter-lcd)](https://github.com/Muhammad2000/inverter-lcd/releases)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Reuse the LCD screen of a solar inverter with an Arduino, an ESP32 or any other microcontroller.** The driver, the full protocol and every icon, documented.

### [Try both screens in your browser](https://muhammad2000.github.io/inverter-lcd/)

| **Mono** | **Color** |
|---|---|
| ![Mono screen with 230 V input and 25.3 V battery](docs/mono.png) | ![Color screen with the energy flow from grid to house](docs/color.png) |
| 8 digits, 128 pixels, one HT1621 | 19 digits, 200 pixels, two HT1621 |
| Seen on SUNON PRO; E-SUN uses the same pixel map | Seen on SUNON ULTRA |

Mono and Color are names given by this project. The colors are printed on the glass: software switches each part on or off, it cannot change a color.

## Contents
[Safety](#safety) · [Which screen do I have?](#which-screen-do-i-have) · [Wiring](#wiring) · [Quick start](#quick-start) · [Documentation](#documentation) · [How it works](#how-it-works) · [Troubleshooting](#troubleshooting) · [Status](#status) · [Contributing](#contributing)

## Features
- Text, numbers, icons, backlight and LEDs with ten small functions
- Plain C99: no heap, no floats, no dependencies
- Two short functions to port it to any microcontroller
- Every visible pixel named, for example `MONO_BATTERY` or `COLOR_GRID`
- Virtual screens: click icons, type digits, copy the exact bytes
- Tested against simulated HT1621 chips; built for Uno and ESP32 on every push

## Safety
> [!CAUTION]
> **Take the screen off the inverter before you connect anything to it.** On a live inverter the ground of the screen is tied to the AC output neutral. A USB cable, an oscilloscope or a hand on it can be deadly. Inverter capacitors stay charged for minutes after switch-off. Use an isolated 5 V supply.

> [!WARNING]
> **The screen is a 5 V part.** A pressed key puts about 5 V on its line and can destroy an ESP32 or other 3.3 V chip. Use the resistors below.

## Which screen do I have?
- Large icons in several colors, digits in six groups: **Color**.
- White on blue, digits in three groups at the top: **Mono**.

Both have a 10-pin connector in two rows. Another inverter may use the same connector with other pins, so check GND and +5 V with a meter first. The microcontroller cannot detect the type, because the screen cannot be read back.

## Wiring

| Screen pin | Signal | ESP32 | Uno / Nano | Between them on an ESP32 | Between them on an Uno |
|---|---|---|---|---|---|
| 1 | DATA | 23 | 2 | 74HCT125 | 510 Ω in series |
| 2 | WR | 18 | 3 | 74HCT125 | 510 Ω in series |
| 3 | Mono: backlight. Color: CS2 | 21 | 5 | 74HCT125 | 510 Ω in series |
| 4 | CS | 19 | 4 | 74HCT125 | 510 Ω in series |
| 5 | GND | GND | GND | join all grounds | join all grounds |
| 6 | ESC key | 32 | 9 | divider | 10 kΩ to GND |
| 7 | +5 V | supply | supply | 5 V supply, not a GPIO | 5 V supply, not a GPIO |
| 8 | UP key | 33 | 6 | divider | 10 kΩ to GND |
| 9 | DOWN key | 25 | 7 | divider | 10 kΩ to GND |
| 10 | ENTER key | 26 | 8 | divider | 10 kΩ to GND |

```text
Key divider for 3.3 V chips               Output buffer for 3.3 V chips

key ---[ 2k ]---+--- GPIO                 GPIO ---|74HCT125>---[ 510R ]--- screen
                |                         74HCT125: pin 14 = +5 V, pin 7 = GND,
             [ 3.6k ]                     enable pins 1, 4, 10, 13 = GND
                |
               GND        5 V becomes 3.2 V
```

## Quick start

### Arduino IDE
1. On this page: **Code > Download ZIP**.
2. Arduino IDE: **Sketch > Include Library > Add .ZIP Library**.
3. **File > Examples > InverterLCD > HelloScreen**. It is written for Mono.
4. For all pixels, the keys, or the Color screen: **ScreenDemo**, and choose the type in `#define SCREEN`.

### The idea in five lines
```c
inverter_lcd_init(&lcd, INVERTER_LCD_MONO, pin, wait_us);
inverter_lcd_text(&lcd, 0, "bAt");
inverter_lcd_num(&lcd, 5, 3, 253, 1);        // 25.3
inverter_lcd_pixel(&lcd, MONO_V, 1);
inverter_lcd_flush(&lcd);                    // now it is on the glass
```
`pin` sets one of four outputs and `wait_us` waits. [HelloScreen](examples/HelloScreen/HelloScreen.ino) is the complete sketch.

## Documentation

| | |
|---|---|
| [Protocol guide](docs/protocol.md) | Connector, voltages, bus, start commands, digits, **all pixel tables** |
| [API reference](docs/api.md) | Every function, digit numbers, characters |
| [Porting](docs/porting.md) | STM32, ESP-IDF, Raspberry Pi Pico, others |
| [Virtual screens](https://muhammad2000.github.io/inverter-lcd/) | Try a picture and copy its bytes; also works offline from [`docs/index.html`](docs/index.html) |
| [Real Mono screen](docs/mono-all-on.jpg) | Photo with every pixel on |
| [Changelog](CHANGELOG.md) | What changed |

## How it works

```mermaid
flowchart LR
  A[text, num, pixel] --> B[picture in memory<br>1 bit per pixel]
  B -->|flush| C[pin and wait_us<br>your two functions]
  C -->|DATA, WR, CS| D[HT1621<br>Mono: 1, Color: 2]
  D --> E[glass]
```

The HT1621 holds one bit for each LCD segment. A frame is `101`, a 6-bit address and then the pixels in number order, one bit per rising edge of WR. Commands start with `100`. On the Mono board two spare outputs of the chip also drive the green LEDs. Details: [protocol guide](docs/protocol.md).

## Troubleshooting

| What you see | Likely cause |
|---|---|
| Nothing, no backlight | +5 V or GND missing; Mono: pin 3 not high |
| Backlight, no segments | DATA, WR or CS swapped; 3.3 V signals without a buffer |
| Random segments | Wrong type chosen: Mono and Color have different maps |
| Segments a and b missing on a Color screen | CS not high long enough before the first command: `wait_us` too short |
| Old digits stay | No `inverter_lcd_clear` before the new picture |
| Picture changes only sometimes | `inverter_lcd_flush` missing |
| Garbage after a motor or relay switches | Call `inverter_lcd_setup` every 2 s, shorten the cable |
| Red LED on with the clock or wrench | Normal: on Mono, pixels 56-59 light it too |
| UP and DOWN swapped | Normal on some keypads: swap the two pins |

## Status
Version 0.9: **the driver has not yet run on a real screen.**

| | Mono | Color |
|---|---|---|
| Pixel map and bus | seen working on the real screen, with separate test firmware | same |
| This driver | passes the simulated-chip test | passes the simulated-chip test |
| Arduino Uno, ESP32 | compiles, not run | compiles, not run |

If you try it, please send a [screen report](https://github.com/Muhammad2000/inverter-lcd/issues/new/choose), good or bad.

## Contributing
Reports from other inverters are the most useful help. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License
[MIT](LICENSE). Use it at your own risk.

An independent project, not affiliated with or endorsed by SUNON, E-SUN or Holtek. Their names are used only to say what this fits.
