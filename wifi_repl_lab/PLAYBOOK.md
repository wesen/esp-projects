# Wi-Fi REPL Playbook

This playbook explains the working setup for `wifi_repl_lab` and the exact flow
that now works on the local board.

## Purpose

`wifi_repl_lab` is a small ESP-IDF sample project for configuring Wi-Fi station
connectivity from a console REPL, then optionally persisting that profile in
NVS for later boot restore.

Known working assumptions:
- target chip: `ESP32-S3`
- image header flash size: `2MB`
- primary console transport: `USB Serial/JTAG`
- current local monitor path: `/dev/cu.usbmodem2101`
- runtime Wi-Fi state stays app-managed
- persistence is explicit and app-managed in NVS namespace `wifi_repl`

## Key Files

- `sdkconfig.defaults`
  Source-controlled target, flash, and console defaults.
- `main/repl_main.c`
  NVS init, boot profile restore, REPL prompt, and console transport setup.
- `main/wifi_manager.c`
  Wi-Fi init, scan, join, disconnect, status, NVS save/load/clear, and boot
  auto-connect.
- `main/cmd_wifi_lab.c`
  REPL command registration and user-facing command output.

## Shell Setup

From the project directory:

```bash
cd /Users/kball/git/embedded/esp/projects/wifi_repl_lab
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
- `Project name: wifi_repl_lab`
- `Console transport: USB Serial/JTAG`
- either `saved Wi-Fi profile restored`, `saved Wi-Fi profile restored and connected`, or `no saved Wi-Fi profile`
- `wifi_repl>`

Exit the monitor with `Ctrl+]`.

## First Working Session

Use this flow to confirm the REPL and Wi-Fi path are healthy:

```text
help
wifi_status
wifi_scan
wifi_join MyNetwork hunter2
wifi_status
```

Expected behavior:
- `wifi_scan` prints a numbered AP list with RSSI and auth mode
- `wifi_join` prints `connecting to '...'`, then `connected`, then an IPv4
  address on success
- `wifi_status` shows `initialized: yes`, `mode: STA`, and `connected: yes`

For an open network:

```text
wifi_join OpenNetwork
```

## Persistence Workflow

This project uses explicit save/load behavior. Joining a network does not save
it automatically.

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

After reboot, confirm the restored state:

```text
wifi_status
```

Expected status after a saved and auto-connect-enabled profile:
- `have_credentials: yes`
- `saved_profile: yes`
- `auto_connect: yes`
- `connected: yes`

If you want the saved profile loaded into runtime state without connecting:

```text
wifi_load
wifi_status
```

If you want to remove persisted credentials:

```text
wifi_clear
wifi_status
```

Important behavior:
- `wifi_save` stores the current runtime SSID/password plus `auto_connect`
- `wifi_load` loads saved credentials into runtime state but does not connect
- `wifi_clear` clears the saved profile and disables saved auto-connect
- `wifi_clear` does not forcibly disconnect a live session
- `wifi_autoconnect on|off` updates the saved boot preference in NVS
- boot auto-connect only happens if a saved profile exists and `auto_connect`
  is enabled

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

Useful fields:
- `have_credentials`
- `saved_profile`
- `auto_connect`
- `connected`
- `ssid`
- `mode`
- `ipv4`
- `last_disconnect_reason`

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

This matters because console transport changes can appear to be ignored if the
old `sdkconfig` still says UART.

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

If the REPL prompt appears but typed commands do not behave correctly:
- check the boot log for `Console transport: USB Serial/JTAG`
- inspect `sdkconfig`, not just `sdkconfig.defaults`
- regenerate `sdkconfig` if defaults changed after the first build

If `wifi_join` fails:
- run `wifi_scan` first to confirm the AP is visible
- check password and auth mode
- run `wifi_status`
- inspect `last_disconnect_reason`

If boot restore does not reconnect:
- run `wifi_status` and check `saved_profile` and `auto_connect`
- remember that `wifi_join` alone does not persist anything
- use `wifi_save` and `wifi_autoconnect on`, then reboot again

If Git shows local ESP-IDF build noise:
- do not commit `sdkconfig`
- do not commit `build/`
- keep `sdkconfig.defaults` under source control
