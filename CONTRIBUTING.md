# Contributing

## Most wanted
1. **Reports from real screens.** Which inverter, which screen, which microcontroller, what works. This is what version 1.0.0 is waiting for.
2. **Other inverters** that use one of these screens.
3. **Open facts** in the [protocol guide](docs/protocol.md): supply current, which green LED is which, the nine Color pixels that light nothing visible.

Use the issue forms. A straight, sharp photo of the whole screen helps most.

## Changing code
Run the tests before a pull request. They need only `gcc` and `node`:

```sh
gcc -std=c99 -Wall -Wextra -Werror -Isrc test/test_driver.c src/inverter_lcd.c -o test_driver
./test_driver
./test_driver names > names.txt && node test/check_page.js names.txt
```

- `test_driver.c` contains a model of the HT1621 that listens to the pins, so it checks the real signals.
- `check_page.js` makes sure the web page and the driver use the same pixel numbers.
- Pixel numbers live in `src/inverter_lcd.h`, `docs/index.html` and `docs/protocol.md`. Change all three.
- Keep the driver plain C99, without heap, floats or platform headers. Use `uint_least8_t`: some DSPs have no 8-bit type.

## Facts need a source
Say how you know: measured on a board, read from a drawing, or a guess. The guide marks each one.

## Safety
Never ask anyone to test on a live inverter. The screen must be off the inverter, on an isolated 5 V supply.
