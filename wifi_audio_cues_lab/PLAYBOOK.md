# Wi-Fi Audio Cues Playbook

This playbook explains the current setup for `wifi_audio_cues_lab`.

## Purpose

`wifi_audio_cues_lab` is a small ESP-IDF sample project for configuring Wi-Fi
station connectivity from a console REPL and playing short audio cues for boot,
successful Wi-Fi connection, and failed connection attempts on the M5Stack
AtomS3R-CAM AI Chatbot kit.

Known working assumptions:
- target chip: `ESP32-S3`
- image header flash size: `2MB`
- primary console transport: `USB Serial/JTAG`
- current local monitor path: `/dev/cu.usbmodem2101`
- runtime Wi-Fi state stays app-managed
- persistence is explicit and app-managed in NVS namespace `wifi_repl`
- audio output path is the Atom EchoS3R base: `ES8311` codec + `NS4150B`
  amplifier + onboard speaker

## Hardware Pin Map

The vendored audio backend is currently wired to the Atom EchoS3R pin map from
the vendor docs:

- `G38` I2C SDA
- `G39` I2C SCL
- `G5` I2S DOUT
- `G6` I2S WS
- `G8` I2S BCLK
- `G7` I2S DIN

The current backend only uses playback. The Atomic Echo Base output path is
also unmuted through its onboard `PI4IOE5V6408` I/O expander over I2C.

## Key Files

- `sdkconfig.defaults`
  Source-controlled target, flash, and console defaults.
- `main/repl_main.c`
  NVS init, audio cue player init, boot cue enqueue, boot profile restore,
  REPL prompt, and console transport setup.
- `main/wifi_manager.c`
  Wi-Fi init, scan, join, disconnect, status, NVS save/load/clear, boot
  auto-connect, and success/failure event callbacks.
- `main/cmd_wifi_lab.c`
  REPL Wi-Fi command registration and user-facing command output.
- `main/cmd_audio_cues.c`
  Manual cue commands for bring-up and queue testing.
- `main/audio_cue_player.c`
  Data-driven cue definitions, pending-only deduplication, queueing, and the
  playback task.
- `main/audio_backend_es8311.c`
  I2C, I2S, output-expander unmute, and sample generation backend for the
  speaker path.
- `main/vendor_es8311.c`
  Minimal vendored ES8311 bring-up adapted from Espressif's `esp-bsp`
  component.

## Shell Setup

From the project directory:

```bash
cd /Users/kball/git/embedded/esp/projects/wifi_audio_cues_lab
source ../../esp-idf/export.sh
```

## Build And Flash

Generate config and build:

```bash
idf.py reconfigure
idf.py build
```

Flash and monitor:

```bash
idf.py -p /dev/cu.usbmodem2101 flash monitor
```

Expected boot output includes:
- `Project name: wifi_audio_cues_lab`
- `Console transport: USB Serial/JTAG`
- `audio_backend: audio backend ready`
- either `saved Wi-Fi profile restored`, `saved Wi-Fi profile restored and connected`, or `no saved Wi-Fi profile`
- `wifi_audio>`

Exit the monitor with `Ctrl+]`.

## First Audio Session

Use this flow to confirm the REPL and audio path are healthy:

```text
help
cue_boot
cue_success
cue_failure
```

Expected behavior:
- each command prints `queued ...`
- the device should play the boot cue and the two Wi-Fi outcome cues in order
- repeated identical commands issued while a cue is pending should not pile up
  duplicate pending entries

## Wi-Fi Validation Session

Use this flow to confirm the Wi-Fi-triggered cues:

```text
wifi_status
wifi_scan
wifi_join MyNetwork hunter2
wifi_status
```

Expected success behavior:
- `wifi_join` prints `connecting to '...'`, then `connected`, then an IPv4
  address on success
- a success cue should play after the IP acquisition path
- `wifi_status` should show `connected: yes`

To exercise the failure path, try incorrect credentials or an unreachable SSID:

```text
wifi_join WrongNetwork badpass
```

Expected failure behavior:
- `wifi_join` should eventually print a failure or timeout
- a failure cue should play after retry budget exhaustion or timeout

## Persistence Workflow

This project still uses explicit save/load behavior. Joining a network does not
save it automatically.

Working persistence flow:

```text
wifi_scan
wifi_join MyNetwork hunter2
wifi_save
wifi_autoconnect on
wifi_status
```

Then reboot the board and watch the boot log. On a successful restore path you
should see one of these messages:
- `saved Wi-Fi profile restored`
- `saved Wi-Fi profile restored and connected`

## Command Reference

### `wifi_scan`

Scans visible access points.

```text
wifi_scan
```

### `wifi_join <ssid> [pass]`

Sets runtime credentials and connects as a station.

```text
wifi_join MyNetwork hunter2
wifi_join OpenNetwork
```

This command retries a few times during the active join flow, but the project
does not run indefinite background reconnect logic.

### `wifi_status`

Prints current Wi-Fi manager state.

```text
wifi_status
```

### `wifi_disconnect`

Disconnects the current station session.

```text
wifi_disconnect
```

### `wifi_save`

Writes the current runtime profile to NVS.

```text
wifi_save
```

### `wifi_load`

Loads the saved profile from NVS into runtime state without connecting.

```text
wifi_load
```

### `wifi_clear`

Removes the saved profile from NVS and clears the saved auto-connect flag.

```text
wifi_clear
```

### `wifi_autoconnect <on|off>`

Sets the boot auto-connect preference stored in NVS.

```text
wifi_autoconnect on
wifi_autoconnect off
```

### `cue_boot`

Queues the boot cue manually.

```text
cue_boot
```

### `cue_success`

Queues the Wi-Fi success cue manually.

```text
cue_success
```

### `cue_failure`

Queues the Wi-Fi failure cue manually.

```text
cue_failure
```

## Cue Definitions

The current cues are data-driven tables in `main/audio_cue_player.c`:

- boot: `C4 -> E4 -> G4`
- Wi-Fi success: `C4 -> E4 -> G4`
- Wi-Fi failure: `C4 -> Eb4 -> G4`

Each cue currently targets about `500 ms` total duration using note and rest
steps stored in separate per-cue tables.

Queue behavior:
- the current cue is never interrupted
- new cues queue behind the currently playing cue
- identical pending cues are deduplicated at enqueue time
- deduplication does not suppress the cue currently playing

## Console Transport Confirmation

The console REPL only works correctly if the resolved build config and the code
agree on the transport.

This project is intended to use `USB Serial/JTAG`, not the default UART
console. The firmware-side confirmation is the boot log line:

```text
Console transport: USB Serial/JTAG
```

That line is emitted by `main/repl_main.c` when the build resolves to the USB
Serial/JTAG console path.

## Important ESP-IDF Config Rule

`sdkconfig.defaults` does not override an existing `sdkconfig`.

Meaning:
- `sdkconfig.defaults` is the intended baseline
- `sdkconfig` is the generated config actually used by the build

If you change `sdkconfig.defaults`, regenerate `sdkconfig` explicitly:

```bash
mv sdkconfig sdkconfig.bak
mv sdkconfig.old sdkconfig.old.bak 2>/dev/null || true
idf.py reconfigure
```

Then confirm the resolved console config:

```bash
rg "CONFIG_ESP_CONSOLE_(UART|USB_SERIAL_JTAG|SECONDARY)" sdkconfig
```

## Current Validation State

What is already validated:
- `idf.py reconfigure build` passes for this project on ESP-IDF v5.1
- the binary still fits within the `2MB` image header convention
- the backend now matches the `AtomS3R-CAM + Atomic Echo Base` pin map instead
  of the standalone Atom EchoS3R pin map

What still needs on-device confirmation:
- speaker output is audible with the current vendored ES8311 setup
- success and failure cues fire on real Wi-Fi outcomes
- queue ordering and deduplication are audible and match expectations
