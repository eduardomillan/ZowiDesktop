# Loading Firmware onto the Robot

## Table of contents

- [Overview](#overview)
- [Firmware Format](#firmware-format)
- [Upload Protocol](#upload-protocol)
- [Transport](#transport)
- [Upload Modes](#upload-modes)
- [Summary](#summary)
- [Working Over USB](#working-over-usb)
- [Arduino Nano boards (Otto DIY and others)](#arduino-nano-boards-otto-diy-and-others)
  - [`scripts/flash_nano.sh`](#scriptsflash_nanosh)
  - [Otto DIY robots](#otto-diy-robots)
- [Project Firmware: ZOWI_DESKTOP_FW (planned)](#project-firmware-zowi_desktop_fw-planned)

## Overview

ZowiDesktop **does not use PlatformIO** or an external `avrdude`. It is a
cross-platform desktop application built with **Qt/QML and C++ (CMake)** that
flashes firmware to the robot by implementing the bootloader protocol itself.

## Firmware Format

Firmware images are shipped as **Intel HEX** files, bundled under
`src/firmware/`:

- `ZOWI_BASE_v2.hex` — factory firmware (from zowiLibs)
- `ZOWI_Alarm_v2.hex` — Robot Alarm game firmware (from zowiLibs)
- `ZOWI_Adivinawi_v2.hex` — Adivinawi game firmware (from zowiLibs)
- `ZOWI_DESKTOP_FW.hex` — *planned*: the project's own firmware, built in
  this repo (see [ZOWI_DESKTOP_FW](#project-firmware-zowi_desktop_fw-planned))

## Upload Protocol

The upload logic is a self-contained implementation of the
**STK500v1 / Optiboot** bootloader protocol (the same family used by
Arduino / ATmega boards):

- Header: `src/firmware/include/zowi/stk500v1.h`
- Implementation: `src/firmware/src/stk500v1.cpp`

## Transport

Flashing works over **Bluetooth and USB** (USB since 0.4.0), from both the
app and `zowi_cli`. The byte I/O comes from the backends in `src/backends/`:

| Backend | Used for |
|---|---|
| `bt_qt` | Bluetooth through Qt (app) |
| `bt_native` | Bluetooth through WinRT (Windows) |
| `bt_serial` | Serial port on Linux: USB (`/dev/ttyUSB*`, `/dev/ttyACM*`) or a bound `/dev/rfcomm*` (CLI `--backend serial`) |
| `bt_serial_win` | Serial port on Windows (COM ports) |

The protocol code stays transport-agnostic through the `BootloaderTransport`
abstraction, which the host (CLI / GUI) fills in with three callbacks:

- `send` — send raw bytes to the device.
- `receive` — read available bytes from the device.
- `pump` — pump the host event loop so asynchronous I/O (e.g. Qt signals) can
  run while the protocol blocks waiting for a reply.

The order and timings around the upload live in the core class
`zowi::FirmwareRestore` (used by the app; the CLI still has its own copy,
see TN19):

1. Wait up to 2 s for the battery level and ask for confirmation if it is low.
   If the link drops while the app waits for that answer (TB17), the restore ends as a
   failure at once and the dialog closes; drops in the other steps are part of the sequence.
2. Enter the bootloader:
   - **USB:** reopen the port at the bootloader speed, pulse DTR to reset
     the board, wait 300 ms.
   - **Bluetooth:** drop the link, wait 800 ms, reconnect and wait up to
     10 s for a stable link (+ 300 ms).
3. Upload (one of the modes below).
4. Back to the running firmware (USB: reopen at the running speed and
   reconnect) and report the result.

If the sequence fails after the robot was touched (steps 2 or 3), the core calls
`interrupted` before `finished(false)`; the app then shows a dialog on any screen
(switch Zowi off and on, connect, try again). The robot may be left without its
program: whether it can be flashed again is not verified with a robot (see
`AGENTS.md`, "Testing policy and accepted risks"). A declined battery warning does not
count as interrupted.

## Upload Modes

There are two ways to flash the board (`src/firmware/include/zowi/stk500v1.h`):

1. **`stk500UploadFirmware`** — standard STK500v1 framing:
   soft-reset into bootloader → `STK_GET_SYNC` → `STK_ENTER_PROGMODE` →
   for each 128-byte flash page `STK_LOAD_ADDRESS` + `STK_PROG_PAGE` →
   `STK_LEAVE_PROGMODE` → soft-reset into the new firmware.

2. **`zowiRawHexUploadFirmware`** — streams the raw Intel HEX bytes to the
   device's bootloader (the same stream the original Zowi Android app sent),
   for firmwares whose custom bootloader expects the raw HEX instead of the
   STK500v1 framing. The soft-reset sequence is sent first to reboot the
   running firmware into its bootloader.

## Summary

The flashing behaviour is equivalent to what `avrdude` / the Arduino IDE do
(STK500v1 over Intel HEX), but it is embedded in the application and runs
over Bluetooth or USB, without PlatformIO or an external `avrdude`.

## Working Over USB

Computers without Bluetooth can drive and flash the robot through a USB
cable. Everything listed as missing before 0.4.0 is in place:

- **Port selection:** `zowi_cli ports` lists `/dev/ttyUSB*` and
  `/dev/ttyACM*` (COM ports on Windows); every robot command takes
  `--backend usb --tty <port>`. The app finds the port by itself: it tries
  each candidate, asks for the program id (`&&I`) and keeps the first one
  that answers like a Zowi (`zowi::UsbProbe`).
- **Speeds:** two config keys, `usb_baud` (running firmware, 115200) and
  `usb_bootloader_baud` (upload, 115200 for Optiboot); the CLI takes
  `--baud`. Old Nano bootloaders need 57600, see the next section.
- **App:** the transport is not picked by hand. The app registers the robot
  on Bluetooth or USB and follows a situation state machine
  (`docs/project/TRANSPORT_HOWTO.md`); Settings shows the status and offers
  restore over the transport in use.
- **Linux permissions:** `--backend serial` (rfcomm) needs `cap_net_admin`
  (`scripts/grant_bluetooth_cap.sh`); plain USB only needs access to the
  serial device (usually the `dialout` group).

## Arduino Nano boards (Otto DIY and others)

The Zowi firmware also flashes onto an Arduino Nano: it has the same
ATmega328P chip (signature `0x1e950f`). What changes is the bootloader
speed:

| Board | Bootloader | Upload speed |
|---|---|---|
| Zowi board, Arduino UNO, new Nanos | Optiboot (0.5 KB) | **115200** |
| Old Nanos (and many clones) | ATmegaBOOT (2 KB) | **57600** |

At the wrong speed the upload stops with "Failed to synchronize with the
bootloader (no STK_INSYNC/STK_OK)". Nothing is written, so it is safe to
retry at the other speed.

### `scripts/flash_nano.sh`

A small wrapper around `zowi_cli restore` for USB boards whose speed is not
known:

```bash
scripts/flash_nano.sh                    # /dev/ttyUSB0, tries 115200 then 57600
scripts/flash_nano.sh /dev/ttyUSB1       # another port
scripts/flash_nano.sh /dev/ttyUSB0 57600 # one speed only
ZOWI_CLI=/usr/bin/zowi_cli scripts/flash_nano.sh   # another zowi_cli (default: ./build/src/cli/zowi_cli)
```

- It runs from the repository root, whichever folder you start it from.
- For each speed it runs
  `zowi_cli restore --backend usb --tty <port> --baud <speed>`, which uploads
  the bundled `ZOWI_BASE_v2.hex` (no `-f` needed). It waits 2 s between tries,
  so the board leaves the bootloader.
- It stops at the first speed that succeeds, and exits with 1 if none does,
  if the port does not exist or if `zowi_cli` is not built.
- Close the app and any serial monitor first: the port must be free.

**Known false failure.** After a good upload (progress at 100 %),
`zowi_cli` may end with "Firmware upload finished, but no app ID was received
within 10s", and the script then tries the next speed and reports a failure.
The upload worked: the final check listens at the bootloader speed (57600)
while the firmware talks at 115200. Confirm with
`zowi_cli status --backend usb --tty /dev/ttyUSB0`, which should show
`App ID: ZOWI_BASE_v2`. The fix belongs to the CLI flashing refactor (TN19).

### Otto DIY robots

The stock `ZOWI_BASE_v2` does **not** work on an Otto as it is: with no
battery reader it hangs in the low-battery alarm at boot and never reads
commands. See [OTTO_DESKTOP.md](../project/OTTO_DESKTOP.md) and the proposal in
[FW_DESKTOP.md](FW_DESKTOP.md#proposal-one-source-for-zowi-and-otto).

## Project Firmware: ZOWI_DESKTOP_FW (planned)

The project's own firmware (new read-back commands, the TN8/TM2 changes and
the one-source Zowi/Otto proposal) is designed in
[FW_DESKTOP.md](FW_DESKTOP.md). Once built, its `.hex` is flashed with the
same machinery described in this document.
