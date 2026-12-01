# Standalone Temperature Display

Firmware for a Waveshare RP2350-Zero that reads four MAX6675 thermocouples and
shows rounded Fahrenheit temperatures on a 16×2 HD44780-compatible LCD with a
PCF8574 I²C backpack. The status LED reports sensor and system status.

The firmware is standalone: it has no custom USB protocol, custom bootloader,
or in-application firmware updater.

## USB temperature output

The USB CDC serial port emits one report per second after the first sensor
conversion. A valid channel is reported in Fahrenheit with its MAX6675 raw
frame, for example:

```text
TC1=70.3F raw=0x02A8  TC2=69.8F raw=0x02A0  TC3=70.7F raw=0x02B0  TC4=71.2F raw=0x02B8
```

`OPEN` means the MAX6675 detected an open thermocouple input; `FRAME` means
bit D15 was set and the SPI frame should not be trusted. The LCD shows the
affected channels as `TC ERR: 1,3` and `CHECK CONNECTION`. Use the USB raw
frame to diagnose a sensor or wiring fault.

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
  (dedicated chip select for channels 1–4). Their SO/MISO pins are shared.
  The bus is deliberately configured for a conservative 100 kHz clock.
- Every MAX6675 breakout must use 3.3 V and have a low-resistance common
  ground connection to the RP2350 and the other breakouts.
- The LCD backpack uses I²C1: GP14 (SDA), GP15 (SCL), address `0x27`.
- GP26 controls the LCD power MOSFET.
- GP16 controls the onboard WS2812 status LED.

Update these values if the hardware wiring or LCD I²C address changes.

## MAX6675 troubleshooting reference

### High-resistance ground caused corrupted sensor frames

**Observed symptoms:** In a 70 °F room, channels produced impossible and
rapidly changing values (including 32 °F, hundreds of degrees Fahrenheit),
with occasional `OPEN` and `FRAME` reports. The affected channels changed
when the enclosure or probe wiring moved. Reducing the SPI clock from 1 MHz
to 100 kHz and reducing the sample rate did not resolve the problem.

**Root cause:** The ground connections for channels 1 and 3 measured
approximately 12–20 Ω, while working channels measured about 0.2 Ω. The
MAX6675 boards therefore lacked a reliable logic reference to the RP2350.
This corrupted the shared MISO data and prevented reliable chip-select
behavior.

**Fix:** Repair or replace the ground connections so each breakout has a
low-resistance path to the common ground. Do not rely on a loose protoboard
contact; solder or otherwise mechanically secure the ground connection.

**Verification:** With the ground repaired, every channel returned stable
raw frames and readings of 68.9–72.1 °F in the same room. Normal room-air
readings should be close together; the MAX6675 resolution is 0.25 °C
(0.45 °F).

### Diagnostic checklist

1. Check USB output for `OPEN`, `FRAME`, `raw=0x0000`, or implausible values.
2. Measure continuity/resistance from each MAX6675 GND pin to Pico ground;
   it should be close to the working channels, not tens of ohms.
3. Verify 3.3 V, shared ground, shared SO/MISO, shared SCK, and the separate
   CS paths GP1/GP6/GP7/GP8.
4. Move or swap probes and breakout connections only with power removed. If
   a fault follows the probe, inspect its lead and terminal; if it stays with
   a channel, inspect that breakout and its power, ground, CS, and SO wiring.
