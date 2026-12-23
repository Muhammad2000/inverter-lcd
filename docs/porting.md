# Using it on another microcontroller

Copy `src/inverter_lcd.c` and `src/inverter_lcd.h` into your project and write two functions. Set the four pins as outputs before `inverter_lcd_init`. These snippets are starting points and have not been run on hardware.

## STM32 (HAL)

```c
static GPIO_TypeDef *const port[4] = { GPIOA, GPIOA, GPIOA, GPIOA };
static const uint16_t io[4] = { GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_6, GPIO_PIN_7 };   /* DATA, WR, CS, pin 3 */

static void pin(uint_least8_t line, uint_least8_t level)
{
    HAL_GPIO_WritePin(port[line], io[line], level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
static void wait_us(uint16_t us)
{
    volatile uint32_t n = us * (SystemCoreClock / 1000000u);     /* longer than needed is fine */
    while (n--) { }
}
```

## ESP-IDF

```c
static const gpio_num_t io[4] = { GPIO_NUM_23, GPIO_NUM_18, GPIO_NUM_19, GPIO_NUM_21 };
static void pin(uint_least8_t line, uint_least8_t level) { gpio_set_level(io[line], level); }
static void wait_us(uint16_t us) { esp_rom_delay_us(us); }
```

## Raspberry Pi Pico

```c
static const uint io[4] = { 2, 3, 4, 5 };
static void pin(uint_least8_t line, uint_least8_t level) { gpio_put(io[line], level); }
static void wait_us(uint16_t us) { sleep_us(us); }
```

## Rules
- **Voltage:** the screen is a 5 V part. For a 3.3 V microcontroller see [levels](protocol.md#levels-this-is-a-5-v-interface).
- **Waiting too long is harmless, too short is not.** The clock must stay below 300 kHz at 5 V.
- **DSPs without an 8-bit type** (TI C2000) are supported. The pins may be driven through set and clear registers.
- An RTOS may interrupt a transfer at any point. The chip simply waits for the next clock.
