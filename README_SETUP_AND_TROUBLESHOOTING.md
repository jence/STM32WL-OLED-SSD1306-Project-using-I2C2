# OLEDControl_WLE5CCU6_I2C2 - STM32WLE5CCU6 + SSD1306 128x32

Same application as the Nucleo-F334R8 project (JENCE animation, then clock / date / weekday),
now on **I2C2: PA12 = SCL (pin 35), PA11 = SDA (pin 34)** (alternate function 4), OLED address 0x3C.
External pull-ups: 10 kOhm on SDA and SCL (to 3.3 V). Internal pull-ups are also enabled.

## Everything that is configured (and where)
| Item | Value | Where |
|---|---|---|
| System clock | MSI 48 MHz (range 11), core voltage scale 1 | `SystemClock_Config()` in main.c |
| Flash latency | 2 wait states (required at 48 MHz) | `HAL_RCC_ClockConfig(..., FLASH_LATENCY_2)` |
| AHB (HCLK) divider | /1 -> 48 MHz | `AHBCLKDivider` |
| AHB3 (HCLK3) divider | /1 -> 48 MHz | `AHBCLK3Divider` |
| APB1 (PCLK1) divider | /1 -> 48 MHz | `APB1CLKDivider` |
| APB2 (PCLK2) divider | /1 -> 48 MHz | `APB2CLKDivider` |
| I2C2 kernel clock | PCLK1 (explicit) | `HAL_I2C_MspInit()` in i2c.c |
| I2C mode / speed | Standard mode, 100 kHz (optional Fast mode 400 kHz) | `OLED_I2C_SPEED_KHZ` in i2c.c |
| TIMINGR register | 0xB0521113 (100 kHz) / 0x20710B15 (400 kHz) | i2c.c, derivation in the comment |
| Addressing | 7-bit | `AddressingMode` |
| Analog filter / digital filter | enabled / 0 | `MX_I2C2_Init()` |
| Clock stretching | enabled (default) | `NoStretchMode` |
| Pins | PA12 SCL, PA11 SDA, AF4 (`GPIO_AF4_I2C2`), **open-drain** | `HAL_I2C_MspInit()` |
| Pull-ups | internal **pull-up ON** + your external 10 kOhm | `HAL_I2C_MspInit()` (USER CODE) |
| GPIO speed | **HIGH** (fast, clean edges) | `HAL_I2C_MspInit()` (USER CODE) |
| Safety check | program stops in Error_Handler() if PCLK1 != 48 MHz (timing would be wrong) | `MX_I2C2_Init()` |
| Driver | `hi2c2`, address `0x3C << 1`, 128 x 32 | `Drivers/OLED/ssd1306_conf.h` |
| RTC | LSE 32.768 kHz, set from build time once, survives resets | rtc.c |

### Why Standard mode 100 kHz is the default
Pull-up resistance = 10 kOhm (external) || ~40 kOhm (internal) = about 8 kOhm. Rise time = 0.847 x R x C:
| Bus capacitance | rise time | Standard mode (<= 1000 ns) | Fast mode (<= 300 ns) |
|---|---|---|---|
| 20 pF | 136 ns | OK | OK |
| 50 pF | 339 ns | OK | slightly over |
| 100 pF | 678 ns | OK | over |
| 150 pF | 1017 ns | over | over |
Low-level sink current = 0.36 mA (limit 3 mA) -> OK. 100 kHz is within spec up to about 145 pF of wiring and is as fast as the
original Nucleo project (which ran ~100 kHz), so the animation runs at the same speed. If you want 400 kHz, set
`#define OLED_I2C_SPEED_KHZ 400` in i2c.c; it normally works with an SSD1306 but is marginal with 10 kOhm pull-ups.
To make 400 kHz fully in-spec use stronger pull-ups (2.2 - 4.7 kOhm).

GPIO "high frequency" = `GPIO_SPEED_FREQ_HIGH` (slew-rate/drive of the open-drain output). It is enabled; it does not change the I2C speed.

## Build / flash
1. File -> Import -> General -> *Existing Projects into Workspace* -> select this folder.
2. Project -> Clean, then Build (expect 0 errors).
3. Run -> Debug (ST-LINK, SWD) -> Resume.
4. Live Expressions: `oled_i2c_ready`, `oled_stage`, `oled_i2c_error`, `clk_sysclk`, `clk_hclk`, `clk_pclk1`, `clk_pclk2`.
   Expected: all `clk_*` = 48000000, `oled_i2c_ready` = 0, `oled_stage` = 3.

| `oled_stage` | meaning |
|---|---|
| 0 | `OLED_Test()` not reached (clock / RTC / I2C init problem) |
| 0xEE | OLED did NOT acknowledge 0x3C -> halts in Error_Handler() |
| 1 | OLED ACKed |
| 2 | ssd1306_Init() done |
| 3 | "HELLO STM32WL / OLED WORKING!" sent (then animation + clock run) |

`oled_i2c_error` (with stage 0xEE): 0x04 no ACK, 0x20 timeout (bus stuck low), 0x01 bus error, 0x02 arbitration lost.

## If it does not run / LCD does not display
### 1. Does the code run?
Pause the debugger. If you are in `Error_Handler()`, read the call stack (Debug view):
- `HAL_RCC_OscConfig` <- `SystemClock_Config`: 32.768 kHz LSE crystal not starting (check crystal, load caps, PC14/PC15).
  Test workaround: remove `RCC_OSCILLATORTYPE_LSE` / set `LSEState = RCC_LSE_OFF`, and in rtc.c use `RCC_RTCCLKSOURCE_LSI`.
- `MX_I2C2_Init` with `HAL_RCC_GetPCLK1Freq`: PCLK1 is not 48 MHz -> clock tree changed; recompute TIMINGR.
- `HAL_I2C_Init` / `HAL_RCCEx_PeriphCLKConfig`: I2C2 setup failed.
- `OLED_Test` with `oled_stage == 0xEE`: OLED not answering (section 2).
- Cannot connect: check SWDIO/SWCLK/GND/3V3/NRST; use "Connect under reset" in the Debug configuration.

### 2. `oled_stage == 0xEE` (no ACK)
1. Pins: **SCL = PA12 (pin 35), SDA = PA11 (pin 34)**. Swapped wires = no ACK. Pin numbers: PA12 = 35, PA11 = 34.
2. Module header order differs between modules (GND-VCC-SCL-SDA vs VCC-GND-SDA-SCL) - verify with a multimeter.
3. OLED supplied with 3.3 V and common GND with the MCU.
4. With the firmware running (I2C initialised, bus idle) measure SDA and SCL to GND: each must read ~3.3 V.
   ~0 V = short/solder bridge or stuck bus; ~1-2 V = pull-up missing/too weak or wrong resistor value.
5. Address: some modules are 0x3D. Run this scan (temporary, in `USER CODE BEGIN 2` before `OLED_Test()`):
```c
volatile uint8_t found_addr[8]; volatile uint8_t found_cnt = 0;
for (uint8_t a = 1; a < 128; a++)
  if (HAL_I2C_IsDeviceReady(&hi2c2, a << 1, 1, 10) == HAL_OK && found_cnt < 8)
    found_addr[found_cnt++] = a;      /* inspect in Live Expressions */
```
   `found_cnt == 0` -> hardware (wiring/power/pull-ups/solder). Otherwise change `SSD1306_I2C_ADDR` in ssd1306_conf.h
   and the `(0x3C << 1)` in `OLED_Test()` (main.c).
6. Other devices or traces on PA11/PA12 on your carrier (jumpers, RF-switch nets, any SPI wiring) can load or pull the lines: disconnect them for the test.
7. Inspect/reflow the SMD module pads for PA11 and PA12.

### 3. OLED ACKs (`oled_stage` = 3) but picture is wrong
- Blank: try `ssd1306_SetContrast(0xFF);` after `ssd1306_Init()`; confirm the controller is SSD1306 (SH1106 gives shifted/garbage columns -> `SSD1306_X_OFFSET`).
- Upside-down / mirrored: `SSD1306_MIRROR_VERT` / `SSD1306_MIRROR_HORIZ` in ssd1306_conf.h.
- Wrong rows: panel must really be 128x32 (`SSD1306_HEIGHT 32`).

### 4. Build problems
- Project -> Clean. `Drivers/OLED` must be in *Includes* and *Source Location* (already set in .cproject).
- If you change `SystemClock_Config()`, recompute `OLED_I2C_TIMING` (the PCLK1 check will stop the program until you do).
- If you regenerate from the .ioc: Timing, pull-ups, GPIO speed and the application stay (USER CODE blocks / ioc), but the RTC clock
  source returns to LSI unless you pick LSE in CubeMX's Clock Configuration.

### 5. Clock shows wrong time
Time is set once from the firmware build time (marker in backup register DR1 = 0xA5A5). To set again: change `RTC_INIT_MAGIC` in rtc.c,
rebuild, flash. The RTC only survives resets while the MCU stays powered (no VBAT battery = lost at power-off).

### 6. PA11 / PA12 specific notes
- On the STM32WL these two pins can also be SPI1_MISO / SPI1_MOSI (AF5). Nothing else in this project uses them, but if you later add SPI1,
  map it to other pins (e.g. PA5/PA6/PA7 or PB3/PB4/PB5) or it will fight with the OLED bus.
- Keep PA11/PA12 free of any GPIO output code (`GPIO_PIN_11`, `GPIO_PIN_12`) in gpio.c; I2C2 must own both pins.
