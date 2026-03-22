# Wi-Fi Audio Cues Playbook

This playbook explains the current setup for `wifi_audio_cues_lab` and captures
the patterns that worked for recent audio-enabled bring-up on this hardware.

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

## What We Learned

- Treat the target as `AtomS3R-CAM + Atomic Echo Base`, not as the standalone
  Atom EchoS3R board. The wrong pin map makes the codec look dead even though
  the project builds.
- The audio path has three distinct moving parts:
  - I2C reachability to the `ES8311`
  - output-path unmute through the `PI4IOE5V6408` expander
  - I2S framing and sample generation
- Bring-up goes faster if you validate in this order:
  - codec/expander reachable
  - direct sustained tone audible
  - queued cues audible
  - event-driven cues correct
- Short cues can sound "broken" when they are only too quiet. Use a direct tone
  command first so you do not confuse gain issues with queue or event issues.
- Cue identity depends heavily on contour and rhythm. Distinguishable sounds are
  easier to achieve by changing note tables than by changing backend code.

## Recommended Bring-Up Order

Use this sequence for future audio-enabled projects on the same kit:

1. Get the console working first.
2. Confirm `sdkconfig` actually reflects `sdkconfig.defaults`.
3. Prove codec and expander reachability.
4. Prove a direct tone on the speaker.
5. Add a tiny queued cue player.
6. Add manual REPL commands for every cue.
7. Only then wire cues to Wi-Fi or other application events.

This ordering avoids debugging hardware, tone generation, queueing, and event
semantics all at once.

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
audio_diag
tone
cue_boot
cue_success
cue_failure
```

Expected behavior:
- `audio_diag` prints readable codec and expander state
- `tone` plays a sustained tone that is easy to hear
- each command prints `queued ...`
- the device should play the boot cue and the two Wi-Fi outcome cues in order
- repeated identical commands issued while a cue is pending should not pile up
  duplicate pending entries

If `tone` is audible but the cues are not, treat that as a cue-definition or
gain problem, not a transport or codec-reachability problem.

## Audio Debug Workflow

Use this when audio is silent or suspicious.

### 1. Confirm build-time config

Check the resolved config, not just the defaults:

```bash
rg "CONFIG_ESP_CONSOLE_|CONFIG_IDF_TARGET|CONFIG_ESPTOOLPY_FLASHSIZE" sdkconfig
```

Important rule:
- `sdkconfig.defaults` only seeds `sdkconfig`
- changing `sdkconfig.defaults` does not override an existing conflicting
  `sdkconfig`
- if you need the defaults to take effect, regenerate:

```bash
mv sdkconfig sdkconfig.bak
idf.py reconfigure
```

### 2. Confirm backend state from the REPL

```text
audio_diag
```

Useful signs:
- `audio_initialized: yes`
- expected `i2c_pins` and `i2s_pins`
- readable `expander[...]` and `codec[...]` registers

If this fails, fix hardware routing or codec bring-up before touching cues.

### 3. Prove direct output

```text
tone
tone 880 2000
```

If `tone` is silent:
- suspect codec init
- suspect expander mute state
- suspect I2S framing

If `tone` is audible but cues are not:
- suspect cue gain
- suspect cue note tables
- suspect cue durations or rests

### 4. Only then test event cues

```text
cue_boot
cue_success
cue_failure
```

Then exercise the real app event flow.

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

### `audio_diag`

Prints backend state and key codec/expander registers.

```text
audio_diag
```

### `tone [hz] [ms]`

Plays a direct test tone through the speaker path.

```text
tone
tone 880 2000
```

## Cue Definitions

The current cues are data-driven tables in `main/audio_cue_player.c`:

- boot: sustained `A4` for `500 ms`
- Wi-Fi success: `C4 -> E4 -> G4`
- Wi-Fi failure: two short `G4` beeps, then `G4 -> Eb4 -> C4`

## Cue Design Guidelines

For future work:

- keep cue definitions in small data tables, not hard-coded logic branches
- change rhythm and contour before changing backend code
- reserve direct tones for hardware validation, not product behavior
- keep manual REPL commands for every cue during development
- do not wire a new event cue until the manual command sounds right
- if two cues are hard to distinguish, make one of them single-tone or add a
  stronger rhythmic marker

## Suggested Validation Checklist

- `idf.py build` passes
- boot log shows the expected console transport and project name
- `audio_diag` returns readable backend state
- `tone` is clearly audible
- `cue_boot`, `cue_success`, and `cue_failure` are all audibly distinct
- back-to-back different cues both play
- repeated identical pending cues do not pile up
- Wi-Fi success and failure events trigger the expected cue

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
