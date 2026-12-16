# Meshtastic for Arduino Nesso N1

Community firmware port of [Meshtastic](https://meshtastic.org/) for the
**Arduino Nesso N1** (ESP32-C6).

This is a fork of the [original Arduino Nesso N1 port](https://github.com/chinderdelis/meshtastic-arduino-nesso-n1) by chinderdelis. The port applies board-specific patches to the [upstream Meshtastic firmware](https://github.com/meshtastic/firmware).

## Releases and source branches

- [Nesso N1 2.8.3 r1](https://github.com/mcrepeau/meshtastic-arduino-nesso-n1/releases/tag/nesso-v2.8.3.65961e2-r1) is the current
  prebuilt release. The 2.8.3 port was tested on an Arduino Nesso N1 and is
  based on [Meshtastic v2.8.3.65961e2 Alpha](https://github.com/meshtastic/firmware/releases/tag/v2.8.3.65961e2).
  The [`meshstatic-2.8.3` branch](https://github.com/mcrepeau/meshtastic-arduino-nesso-n1/tree/meshstatic-2.8.3) contains its patch and build instructions.
- `main` contains the Meshtastic 2.8.1 port. The
  [`nesso-v2.8.1.8e6a88d-r1` tag](https://github.com/mcrepeau/meshtastic-arduino-nesso-n1/tree/nesso-v2.8.1.8e6a88d-r1) marks that baseline.

The build target is `arduino-nesso-n1` (ESP32-C6, 8 MB flash). The
`patches/` directory contains changes to upstream firmware, and `variants/`
contains a reference copy of the board sources. This is an unofficial,
community-maintained port.

## Bluetooth improvements

The port includes three Bluetooth reliability changes:

- **2M PHY and Data Length Extension (DLE)** are now requested on every
  ESP32-C6 connection. The old Pixel 8-era workaround (`#if 0`) is gone, so
  the link negotiates larger packets and a faster PHY.
- **Clean BLE disconnect before reboot.** `Power::reboot()` now tears down the
  BLE link and waits briefly before `ESP.restart()`, so the phone sees a real
  disconnect instead of a stale link. This fixes the "device never re-pairs
  after a settings save / reboot" behaviour, mostly on Android.
- **2M PHY enabled in the controller** through
  `CONFIG_BT_NIMBLE_LL_CFG_FEAT_LE_2M_PHY=y`, so the requested PHY is actually
  available at the NimBLE/controller level.

Result in testing: app commands feel faster, saving settings and rebooting is
quicker, and re-pairing after reboot is reliable. Bluetooth has been tested
and reported as more stable on both Android and iOS.

## Hardware support

These results are from testing the 2.8.1 baseline.

| Feature | Status | Notes |
| --- | --- | --- |
| ESP32-C6 MCU | Working | |
| SX1262 LoRa radio | Working | WaveShare Core1262-868M class SPI module |
| ST7789 TFT display | Working | Landscape, 240×135 |
| Touchscreen (FT5x06, `0x38`) | Working | Polled; shares IRQ line with the system |
| Buttons (PI4IO I2C expanders) | Working | KEY1 / KEY2 |
| Battery gauge (BQ27220) | Working | Read-only voltage and charge percentage |
| Charger (AW32001E) | Working | Initialization and charge status |
| QMP6988 pressure/temperature | Experimental | via Grove/I2C |
| M5Stack CardKB | Working | existing I2C keyboard path |
| Bluetooth (BLE) | Working (beta) | 2M PHY + DLE; stable in testing, see above |
| GPS | Not present | |

## Known issues

- **Bluetooth / BLE is still beta**: it is now stable in testing, but unusual
  phone/OS combinations may still expose edge cases. Please report them.
- The ~7 second countdown before a reboot is upstream Meshtastic behaviour
  (`DEFAULT_REBOOT_SECONDS`), not a bug of this port.
- Some peripheral connections and functions are still unverified or missing.
- Environmental sensor support is limited by I2C address conflicts (see below).
- Beta quality: expect rough edges and breaking changes between builds.

## Quick start (prebuilt image)

Download the 8 MB factory image from the [Nesso N1 2.8.3 r1 release](https://github.com/mcrepeau/meshtastic-arduino-nesso-n1/releases/tag/nesso-v2.8.3.65961e2-r1).
Flash it at offset `0x0` for a fresh install.

```bash
esptool --chip esp32c6 --port /dev/ttyACM0 --baud 921600 \
  write-flash 0x0 NessoN1-Meshtastic-2.8.3.65961e2-8MB.bin
```

For a full flash erase, run this command before the write command above.
It removes the existing firmware and settings.

```bash
esptool --chip esp32c6 --port /dev/ttyACM0 erase-flash
```

Then reset / re-plug the USB cable. If the serial port does not appear, hold
**BOOT**, press and release **RESET**, then release **BOOT**, and retry.

> Flashing the merged image at `0x0` resets the configuration (factory
> settings). The image does **not** contain any personal configuration, WiFi
> credentials, or keys — only bootloader, partitions, application, and the
> LittleFS assets.

### Upgrading an existing installation

To keep your settings on an existing Nesso N1 installation with the same
partition layout, use the app-only image from the same release.

```bash
esptool --chip esp32c6 --port /dev/ttyACM0 --baud 921600 \
  write-flash 0x10000 NessoN1-Meshtastic-2.8.3.65961e2.app.bin
```

If Bluetooth pairing fails after updating, forget the device in your phone's
Bluetooth settings and pair again.

## CI builds

- **Tagged builds.** Pushing a version tag matching `nesso-v*-r*`, such as
  `nesso-v2.8.3.65961e2-r1`, builds the tagged commit and publishes the binaries
  and checksums under [GitHub Releases](https://github.com/mcrepeau/meshtastic-arduino-nesso-n1/releases).
- **On-demand builds.** Open **Actions → Build Nesso N1 firmware → Run workflow**,
  select the branch, and start the run. Download the `nesso-n1-firmware-…`
  artifact from the completed run.

Both build types produce an 8 MB factory image for offset `0x0`, an app-only
image for offset `0x10000`, and `SHA256SUMS.txt`.

## Build from source (2.8.1 baseline)

These instructions apply to `main`. For 2.8.3, follow the
[build instructions on `meshstatic-2.8.3`](https://github.com/mcrepeau/meshtastic-arduino-nesso-n1/tree/meshstatic-2.8.3#build-from-source).

1. Clone the upstream firmware and check out the base tag:

   ```bash
   git clone https://github.com/meshtastic/firmware.git
   cd firmware
   git checkout v2.8.1.8e6a88d
   ```

2. Apply the combined patch:

   ```bash
   git apply /path/to/patches/meshtastic-2.8.1-arduino-nesso-n1.patch
   ```

   (Alternatively, copy `variants/esp32c6/arduino_nesso_n1/` into the tree and
   apply only the `src/` changes; the combined patch already includes both.)

   If you already applied the alpha port patch, apply only the BLE 0.2 delta
   on top of it:

   ```bash
   git apply /path/to/patches/meshtastic-2.8.1-ble0.2.patch
   ```

3. Build the variant with PlatformIO:

   ```bash
   pio run -e arduino-nesso-n1
   ```

   The build target is `arduino-nesso-n1` (ESP32-C6, 8 MB, BLE on, LovyanGFX,
   BQ27220). The touchscreen can be disabled at build time with
   `-D HAS_TOUCHSCREEN=0`.

### Build troubleshooting

If the build stops with `ModuleNotFoundError: No module named
'SCons.Tool.FortranCommon'` (or `can't open file '.../tool-scons/scons.py'`),
the PlatformIO Core `tool-scons` version does not match the version expected
by the pioarduino ESP32 platform (SCons 4.8.1). With PlatformIO Core 6.2.0 the
requirement is read from the uv-cached copy of PlatformIO, so align **both**
copies of `platformio/dependencies.py` to the pioarduino 4.8.1 package:

```text
~/.local/share/pipx/venvs/platformio/lib/python3.12/site-packages/platformio/dependencies.py
~/.platformio/.cache/uv/archive-v0/*/platformio/dependencies.py
```

Use `tool-scons` = `~4.40801.0`, or point it directly at
`https://github.com/pioarduino/registry/releases/download/0.0.1/scons-4.8.1.zip`.

Also note that a stale `sdkconfig.<env>` file wins over `sdkconfig.defaults`:
if a key is already present as `# CONFIG_... is not set`, change it to `=y`
(or delete the file) before rebuilding the IDF libraries.

## Technical notes

### Wi-Fi and Bluetooth (BLE)

Use the Meshtastic phone app's network settings to enter your Wi-Fi SSID and
password.

- On the Nesso N1, Bluetooth can stay connected while the device joins a Wi-Fi
  network. The two settings are independent. If an earlier build switched
  Bluetooth off when you enabled Wi-Fi, use **System → Bluetooth Toggle → Enabled**
  once to turn it back on.
- On ESP32-C6, `NimbleBluetooth::onConnect()` requests 2M PHY
  (`ble_gap_set_prefered_le_phy`) and DLE 251 bytes
  (`ble_gap_set_data_len`). Both calls are logged at info/warn level.
- `NimbleBluetooth::prepareForReboot()` (called from `Power::reboot()` through
  `prepareBleForReboot()`) marks the stack as de-initialising, releases any
  pending BLE read wait, disconnects the current connection and waits 250 ms
  before the reset.
- The controller is built with `CONFIG_BT_NIMBLE_LL_CFG_FEAT_LE_2M_PHY=y` via
  the variant's `custom_sdkconfig`.

### Display

The board uses an ST7789 panel driven through LovyanGFX in landscape
orientation (`TFT_HEIGHT 240`, `TFT_WIDTH 135`, offsets `X -52`, `Y 40`,
`TFT_OFFSET_ROTATION 2`).

Use **Theme** in the on-device display settings to change the screen colors.
The backlight supports on and off, so the brightness slider is unavailable.

### Battery and input power

The BQ27220 supplies voltage and state of charge without reprogramming the gauge.
If only the percentage read fails, Meshtastic estimates charge from the measured
voltage. The power thread retries gauge reads on its normal polling interval and
continues checking external power and the AW32001E charging state independently.

### I2C addresses

- The touchscreen uses address `0x38`, which is also the default AHT10 address
  in Meshtastic. For this board, `0x38` is ignored by the AHT10 auto-detection
  path so the touch controller is not misdetected as an environment sensor.
- The onboard PI4IO expanders use `0x43` and `0x44`.
- CardKB through the Grove/I2C port uses the existing Meshtastic I2C keyboard
  path and needs no board-specific driver.
- **M5Stack Unit ENV III is not compatible** over the Qwiic/Grove port: the
  onboard expander already uses `0x44`, which is also the SHT30 address used by
  ENV III, so the two cannot share the bus. QMP6988 pressure readings are
  supported independently.

### LoRa

The board has been validated with the LoRa frequency slot set explicitly in the
app. A mismatch between the configured slot and the other mesh nodes can look
like successful local TX with no network join.

## Repository layout

```text
patches/
  meshtastic-2.8.1-arduino-nesso-n1.patch  Combined port + BLE 0.2 (all changed files)
  meshtastic-2.8.1-ble0.2.patch            BLE 0.2 delta, for the alpha port patch
variants/                                  Board variant sources (pins, display, touch, GPIO expander, README)
```

## Credits

- [chinderdelis](https://github.com/chinderdelis/meshtastic-arduino-nesso-n1) developed the original Arduino Nesso N1 port.
- [Meshtastic firmware](https://github.com/meshtastic/firmware) — upstream
  project and firmware.
- [Arduino](https://www.arduino.cc/) — Nesso N1 hardware.
- LovyanGFX, RadioLib and the other open-source dependencies used by Meshtastic.

## License

This project follows the upstream Meshtastic firmware license: **GPL-3.0**
(see [LICENSE](LICENSE)).
