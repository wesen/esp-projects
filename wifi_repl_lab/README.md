| Supported Targets | ESP32-S3 |
| ----------------- | -------- |

# Wi-Fi REPL Lab

ESP-IDF sample project for configuring Wi-Fi station connectivity from the
console REPL on the local ESP32-S3 board.

## Goals

- keep the helper-based REPL flow that already works locally
- configure Wi-Fi from REPL commands instead of compile-time Kconfig values
- keep runtime Wi-Fi state readable even when persistence is added
- keep the command set small and namespaced

## Commands

- `wifi_scan`
- `wifi_join <ssid> [pass]`
- `wifi_status`
- `wifi_disconnect`
- `wifi_save`
- `wifi_load`
- `wifi_clear`
- `wifi_autoconnect <on|off>`

## Playbook

See [PLAYBOOK.md](./PLAYBOOK.md) for setup, build, flash, command usage,
transport notes, and `sdkconfig.defaults` regeneration guidance.
