# Wi-Fi REPL Playbook

This playbook explains how to build, run, and use `wifi_repl_lab`.

## Purpose

`wifi_repl_lab` is a small ESP-IDF sample project for configuring Wi-Fi station
connectivity from the console REPL on the local ESP32-S3 board.

Current assumptions:
- target chip: `ESP32-S3`
- image header flash size: `2MB`
- primary console transport: `USB Serial/JTAG`
- current local monitor path: `/dev/cu.usbmodem2101`
- Wi-Fi runtime config stays RAM-backed, with explicit save/load behavior in NVS

## Project Files

- `sdkconfig.defaults`
  Source-controlled target, flash, and console defaults.
- `main/repl_main.c`
  REPL startup, prompt, NVS init, and transport selection.
- `main/wifi_manager.c`
  Wi-Fi init, scan, connect, disconnect, and status logic.
- `main/cmd_wifi_lab.c`
  REPL command registration and command output.

## One-Time Shell Setup

From the project directory:

```bash
cd /Users/kball/git/embedded/esp/projects/wifi_repl_lab
source ../../esp-idf/export.sh
```

## Generate Config And Build

```bash
idf.py reconfigure
idf.py build
```

Expected result:
- target resolves to `esp32s3`
- image is built with `--flash_size 2MB`
- app binary is `build/wifi_repl_lab.bin`

## Flash And Monitor

```bash
idf.py -p /dev/cu.usbmodem2101 flash monitor
```

Expected boot output includes:
- `Project name: wifi_repl_lab`
- `Console transport: USB Serial/JTAG`
- `wifi_repl>`

Exit the monitor with `Ctrl+]`.

## Initial Commands

### `wifi_scan`

Scan visible access points.

Example:

```text
wifi_scan
```

Expected output shape:

```text
found N access point(s)
#   SSID                             RSSI  AUTH
1   ExampleNetwork                  -45   WPA2_PSK
```

### `wifi_join <ssid> [pass]`

Set credentials in RAM and connect as a station.

Examples:

```text
wifi_join MyNetwork hunter2
wifi_join OpenNetwork
```

Expected output shape:

```text
connecting to 'MyNetwork'
connected
ipv4: 192.168.1.50
```

### `wifi_status`

Print current Wi-Fi manager state.

Example:

```text
wifi_status
```

Expected output shape:

```text
initialized: yes
have_credentials: yes
connected: yes
ssid: MyNetwork
mode: STA
ipv4: 192.168.1.50
last_disconnect_reason: 0
```

### `wifi_disconnect`

Disconnect the station cleanly.

Example:

```text
wifi_disconnect
```

### `wifi_save`

Save the current in-RAM Wi-Fi profile to NVS.

Example:

```text
wifi_save
```

### `wifi_load`

Load the saved Wi-Fi profile from NVS into runtime state without forcing a
connection.

Example:

```text
wifi_load
```

### `wifi_clear`

Remove the saved Wi-Fi profile from NVS and disable boot auto-connect.

Example:

```text
wifi_clear
```

### `wifi_autoconnect <on|off>`

Set whether the saved Wi-Fi profile should automatically connect on boot.

Examples:

```text
wifi_autoconnect on
wifi_autoconnect off
```

## Persistence Behavior

- `wifi_join` updates only the current in-RAM credentials and connect flow
- `wifi_save` writes the current profile to NVS namespace `wifi_repl`
- `wifi_load` restores the saved profile into runtime state
- `wifi_clear` removes the saved profile from NVS
- `wifi_autoconnect on|off` controls boot auto-connect for the saved profile
- commands are namespaced to avoid future collisions
- reconnect behavior is conservative:
  retries are limited to the active `wifi_join` flow, not indefinite background reconnects
- boot behavior is explicit:
  if a saved profile exists and `auto_connect` is enabled, the project attempts
  to connect during startup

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

Expected values include:

```text
# CONFIG_ESP_CONSOLE_UART_DEFAULT is not set
CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y
CONFIG_ESP_CONSOLE_SECONDARY_NONE=y
CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG_ENABLED=y
CONFIG_ESP_CONSOLE_UART_NUM=-1
```

## Troubleshooting

If the REPL prompt appears but commands do not respond as expected:
- check the boot log for `Console transport: USB Serial/JTAG`
- inspect `sdkconfig`, not just `sdkconfig.defaults`
- regenerate config if defaults changed

If Wi-Fi commands fail unexpectedly:
- run `wifi_status`
- run `wifi_scan` before `wifi_join`
- check `last_disconnect_reason`
- if persistence is involved, also check:
  - `saved_profile`
  - `auto_connect`

If Git shows local ESP-IDF build noise:
- do not commit `sdkconfig`
- do not commit `build/`
- keep `sdkconfig.defaults` under source control
