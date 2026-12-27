# STM32WLE5 + SSD1306 OLED on I2C2 (PA11 / PA12)

STM32CubeIDE project that drives a **128×32 SSD1306 OLED over I2C2** on an **STM32WLE5CCU6** SMD module.
It shows a start-up test message, plays a **JENCE** logo animation and then runs a **digital clock** (time, date and weekday) from the on-chip RTC.

| | |
|---|---|
| **MCU** | STM32WLE5CCU6 (UFQFPN48, single Cortex-M4) on an SMD module / custom board |
| **Display** | SSD1306, 128×32, I2C, address `0x3C` |
| **Bus** | I2C2, 100 kHz, **PA11 = SDA**, **PA12 = SCL** |
| **IDE / HAL** | STM32CubeIDE 1.19.0, STM32CubeWL firmware package V1.3.1 (HAL) |

## What it does
1. Initialises the clocks, GPIO, I2C2 and the RTC.
2. Checks that the OLED acknowledges address `0x3C`, initialises the SSD1306 and shows
   `HELLO STM32WL` / `OLED WORKING!` for 1.5 s.
3. Plays the **JENCE** letter animation (slides in, holds, slides out).
4. Runs the clock forever, cycling through:

   | Screen | Duration |
   |---|---|
   | Time (12-hour, AM/PM) | 15 s |
   | Date | 3 s |
   | Time | 25 s |
   | Weekday | 2 s |

The RTC is set **once from the firmware build date/time** on the first boot and then keeps counting across resets
(a marker in backup register `DR1`, value `0xA5A5`, remembers that it was set). Without a backup battery the time is lost when power is removed.

## Hardware

### Wiring
```
 STM32WLE5CCU6 module              SSD1306 128x32 OLED (I2C)
 ---------------------             -------------------------
 PA11  (I2C2_SDA)  ───────────────  SDA
 PA12  (I2C2_SCL)  ───────────────  SCL
 3V3               ───────────────  VCC
 GND               ───────────────  GND
```

* **Pull-ups:** I2C needs pull-ups on SDA and SCL. Most SSD1306 modules already have them on board (4.7 kΩ on the author's module),
  so no extra resistors are needed. The firmware also enables the MCU's weak internal pull-up (about 40 kΩ), which only adds a little.
* **Pins:** on the STM32WLE5, I2C2 SDA can be PA11 (or PA15) and I2C2 SCL is PA12, all alternate function 4 (AF4).
  PA11 = SDA / PA12 = SCL is the correct orientation; do not swap them.
* **Supply:** the OLED runs from 3.3 V. The STM32WL has no separate VDDIO2 supply to worry about for these pins.

### Alternative pins
I2C1 on **PA9 (SCL) / PA10 (SDA)** also works on this MCU (AF4). To use it, change the instance (`I2C1`, `hi2c1`) and the pins in
`Core/Src/i2c.c`, and `SSD1306_I2C_PORT` in `Drivers/OLED/ssd1306_conf.h`.

## Configuration summary

| Item | Value |
|---|---|
| System clock | MSI 48 MHz (range 11), voltage scale 1, 2 flash wait states |
| Bus dividers | AHB, AHB3, APB1, APB2 all ÷1 → PCLK1 = 48 MHz |
| I2C2 kernel clock | PCLK1 (48 MHz) |
| I2C mode | Standard mode, 100 kHz, 7-bit addressing |
| I2C timing register | `0xB0521113` (valid for a 48 MHz kernel clock: tLOW 5.0 µs, tHIGH 4.5 µs, ≈97 kHz) |
| Filters | analog filter on, digital filter 0 |
| Pins | PA11 / PA12, AF4, open-drain, internal pull-up on |
| RTC | 24 h calendar, 32.768 kHz LSE crystal |
| OLED driver | SSD1306 C driver (I2C), `SSD1306_HEIGHT 32`, address `0x3C << 1`, handle `hi2c2` |

> If you change `SystemClock_Config()` so that PCLK1 is no longer 48 MHz, the I2C timing value must be recalculated
> (the I2C init stops in `Error_Handler()` when PCLK1 is not 48 MHz).

## Project structure
```
.
├── Core/
│   ├── Inc/                 main.h, i2c.h, rtc.h, gpio.h, HAL config, IRQ header
│   └── Src/
│       ├── main.c           clock setup, JENCE animation, clock/date/weekday screens, OLED start-up test
│       ├── i2c.c            I2C2 init, pins (PA11/PA12), kernel clock, timing
│       ├── rtc.c            RTC init (LSE), set-once-from-build-time logic
│       └── gpio.c, ...      GPIO clocks, interrupts, system files
├── Drivers/
│   ├── OLED/                SSD1306 driver, fonts, ssd1306_conf.h
│   ├── STM32WLxx_HAL_Driver/ ST HAL
│   └── CMSIS/               ST CMSIS
├── OLEDControl_WLE5CCU6_I2C2.ioc   CubeMX configuration
└── STM32WLE5CCUX_FLASH.ld          linker script
```

## Build and flash
1. Install **STM32CubeIDE 1.19.0** (or newer) with the **STM32CubeWL** package.
2. `File → Import → General → Existing Projects into Workspace` and select this folder.
3. `Project → Clean`, then **Build** (hammer icon).
4. Connect an ST-LINK to the SWD pins of the module and use `Run → Debug` (or `Run`) to flash.
5. Power-cycle the board once after flashing if the display does not start.

> Do not regenerate code from the `.ioc` unless you check afterwards that the I2C timing, the pin settings and the code in the
> `USER CODE` blocks are unchanged.

## Configuration options
| What | Where |
|---|---|
| OLED I2C address (`0x3C` / `0x3D`) | `SSD1306_I2C_ADDR` in `Drivers/OLED/ssd1306_conf.h` **and** the address in `OLED_Test()` in `main.c` |
| Re-set the RTC time | change `RTC_INIT_MAGIC` in `Core/Src/rtc.c`, rebuild and flash (time is taken from the build time) |
| Screen durations | `DigitalCounter()` in `main.c` (15 s / 3 s / 25 s / 2 s) |
| Mirror / flip / column offset | `SSD1306_MIRROR_VERT`, `SSD1306_MIRROR_HORIZ`, `SSD1306_X_OFFSET` in `ssd1306_conf.h` |

## Troubleshooting
| Symptom | Things to check |
|---|---|
| Blank display | SDA on PA11 and SCL on PA12 (not swapped); 3.3 V and GND; pull-ups present; OLED address (try `0x3D`) |
| Program stops at start (nothing happens) | The code stops in `Error_Handler()` when the OLED does not acknowledge or the 32.768 kHz crystal does not start. Pause the debugger and look at the call stack; `oled_stage == 0xEE` means no ACK from the OLED |
| Screen works only after a power cycle | The OLED can hold SDA low if the MCU was reset in the middle of a transfer. Power-cycle the board and the OLED |
| Wrong time | The time comes from the build time; rebuild and flash to reset it. Without a backup battery it is lost on power loss |
| Picture mirrored / shifted | Mirror and offset options in `ssd1306_conf.h` |

Debugger variables (Live Expressions): `oled_i2c_ready` (0 = OLED answered), `oled_stage` (3 = test text shown, `0xEE` = no ACK), `oled_i2c_error`.

## Credits and licenses
* SSD1306 driver: originally by **Olivier Van den Eede (4ilo)**, refactored by **Aleksander Alekseev (afiskon)** –
  <https://github.com/afiskon/stm32-ssd1306> (see the upstream repository for its license).
* STM32 HAL and CMSIS: © STMicroelectronics, see the license files in `Drivers/STM32WLxx_HAL_Driver` and `Drivers/CMSIS`.
* Project code: **[add your license here, e.g. MIT]**.
