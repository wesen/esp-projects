# Console REPL Playbook

This playbook explains how to set up, configure, run, and extend the
`console_repl_lab` sample project.

## Purpose

Use this project when you want a small ESP-IDF REPL that is easy to modify
without depending on `esp-idf/examples/...`.

Current assumptions:
- target chip: `ESP32-S3`
- image header flash size: `2MB`
- primary console transport: `USB Serial/JTAG`
- monitor path in the current local setup: `/dev/cu.usbmodem2101`

## Project Files

- `sdkconfig.defaults`
  Source-controlled config intent for target, flash size, and console backend.
- `main/repl_main.c`
  REPL startup, prompt configuration, NVS init, and transport selection.
- `main/cmd_experiment.c`
  Local commands for experimentation.
- `main/cmd_experiment.h`
  Command registration interface.

## One-Time Shell Setup

From the project directory:

```bash
cd /Users/kball/git/embedded/esp/projects/console_repl_lab
source ../../esp-idf/export.sh
```

This exports the ESP-IDF tools and Python environment needed for `idf.py`.

## First Build

Generate config and build:

```bash
idf.py reconfigure
idf.py build
```

Expected result:
- target resolves to `esp32s3`
- image is built with `--flash_size 2MB`

## Flash And Monitor

```bash
idf.py -p /dev/cu.usbmodem2101 flash monitor
```

Expected boot output includes:
- `Project name: console_repl_lab`
- `Console transport: USB Serial/JTAG`
- `repl>`

Exit the monitor with `Ctrl+]`.

## How The REPL Is Configured

The REPL behavior is assembled from two layers:

1. Config layer in `sdkconfig.defaults`
2. Runtime layer in `main/repl_main.c`

Current config choices:

```text
CONFIG_IDF_TARGET="esp32s3"
CONFIG_ESPTOOLPY_FLASHSIZE_2MB=y
CONFIG_ESPTOOLPY_FLASHSIZE="2MB"
# CONFIG_ESP_CONSOLE_UART_DEFAULT is not set
CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y
CONFIG_ESP_CONSOLE_SECONDARY_NONE=y
```

Current runtime behavior:
- initialize NVS
- set prompt to `repl> `
- register `help`
- register local experiment commands
- select the REPL backend from config
- print the selected transport in the boot log

## Transport Selection

The most important configuration choice is which device the console listens on.

For this board and cable setup, the working choice is `USB Serial/JTAG`, not
the default UART console.

In `main/repl_main.c`:
- `esp_console_new_repl_uart(...)` is used when UART is configured
- `esp_console_new_repl_usb_serial_jtag(...)` is used when USB Serial/JTAG is configured

The firmware logs the selected path at startup so you can verify what was built:

```text
I (...) console_repl_lab: Console transport: USB Serial/JTAG
```

## Important ESP-IDF Config Rule

`sdkconfig.defaults` does not override an existing `sdkconfig`.

Meaning:
- `sdkconfig.defaults` is the seed or intended baseline
- `sdkconfig` is the generated config actually used by the build

If you change `sdkconfig.defaults` and the project already has a conflicting
`sdkconfig`, regenerate it explicitly:

```bash
mv sdkconfig sdkconfig.bak
mv sdkconfig.old sdkconfig.old.bak 2>/dev/null || true
idf.py reconfigure
```

Then confirm the resolved config:

```bash
rg "CONFIG_ESP_CONSOLE_(UART|USB_SERIAL_JTAG|SECONDARY)" sdkconfig
```

For the current project, the resolved values should include:

```text
# CONFIG_ESP_CONSOLE_UART_DEFAULT is not set
CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y
CONFIG_ESP_CONSOLE_SECONDARY_NONE=y
CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG_ENABLED=y
CONFIG_ESP_CONSOLE_UART_NUM=-1
```

## Verifying The REPL

After flashing, try:

```text
help
hello
echo one two three
free
```

Expected behavior:
- `help` shows registered commands
- `hello` prints a simple greeting
- `echo` prints back the arguments
- `free` prints current free heap information

## Adding A New Command

Implement new commands in `main/cmd_experiment.c`.

Pattern:
- write a command handler with signature `int cmd_name(int argc, char **argv)`
- describe it with `esp_console_cmd_t`
- register it in `register_experiment_commands()`

Keep command registration local to this file so the REPL entrypoint stays small.

## Changing The Transport Later

If you decide to move back to UART or test another console setup:

1. Change `sdkconfig.defaults`
2. Regenerate `sdkconfig`
3. Rebuild
4. Reflash
5. Confirm the firmware-side transport log

Do not trust a normal rebuild alone if `sdkconfig` already exists.

## Known Constraints

- The board reports physically larger flash than the current `2MB` image header.
- That warning is expected for this project because the current decision is to
  keep the sample conservative and stay on a `2MB` layout.
- Command history persistence has not been added yet.

## Troubleshooting

If the prompt appears but commands do not seem to work:
- check the startup log for `Console transport: ...`
- inspect `sdkconfig` instead of only `sdkconfig.defaults`
- regenerate `sdkconfig` if defaults changed
- verify you are monitoring the expected port

If the project builds with the wrong target:
- inspect `CONFIG_IDF_TARGET` in `sdkconfig`
- regenerate config from `sdkconfig.defaults`

If Git shows local config noise:
- do not commit `sdkconfig`
- do not commit `build/`
- keep only `sdkconfig.defaults` in source control
