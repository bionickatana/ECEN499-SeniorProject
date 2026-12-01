# Standalone Temperature Display

Firmware for a Waveshare RP2350-Zero that reads four MAX6675 thermocouples and
shows rounded Fahrenheit temperatures on a 16×2 HD44780-compatible LCD with a
PCF8574 I²C backpack. The status LED reports sensor and system status.

The firmware is standalone: it has no custom USB protocol, custom bootloader,
or in-application firmware updater.

## Build

Prerequisites: Ruby with Rake, CMake, Ninja, Git, and the ARM embedded
toolchain.

```sh
rake setup
rake build
```

`rake build` produces `build/INL_temperature_nodes.uf2`.

## Flash

```sh
rake flash
```

When the firmware is already running, `picotool` can request a reboot into
BOOTSEL mode and load the image. If the board is not detected, hold **BOOT**
while pressing and releasing **RUN** (or while connecting USB), then run
`rake flash` again or copy the UF2 to the mounted drive.

The RP2350's built-in boot ROM handles UF2 installation.

## Hardware configuration

Pin assignments are centralized at the top of `CMakeLists.txt`:

- Four MAX6675 thermocouples use SPI0: GP2 (SCK), GP0 (MISO), and GP1/6/7/8
  (chip select).
- The LCD backpack uses I²C1: GP14 (SDA), GP15 (SCL), address `0x27`.
- GP26 controls the LCD power MOSFET.
- GP16 controls the onboard WS2812 status LED.

Update these values if the hardware wiring or LCD I²C address changes.
