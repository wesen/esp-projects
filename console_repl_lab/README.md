| Supported Targets | ESP32-S3 |
| ----------------- | -------- |

# Console REPL Lab

Minimal ESP-IDF sample project for experimenting with `esp_console` on the
local ESP32-S3 board.

## Goals

- keep the project independent from `esp-idf/examples/...`
- keep the first command set intentionally small
- keep the current `2MB` image size assumption
- use the same serial monitor workflow that already works locally

## Layout

```text
console_repl_lab/
├── CMakeLists.txt
├── README.md
├── sdkconfig.defaults
└── main/
    ├── CMakeLists.txt
    ├── cmd_experiment.c
    ├── cmd_experiment.h
    └── repl_main.c
```

## Build

```bash
idf.py set-target esp32s3
idf.py build
```

## Flash And Monitor

```bash
idf.py -p /dev/cu.usbmodem2101 flash monitor
```

## Initial Commands

- `help`
- `hello`
- `free`
- `echo`

## Playbook

See [PLAYBOOK.md](./PLAYBOOK.md) for the setup, transport configuration,
`sdkconfig.defaults` regeneration workflow, verification steps, and command
extension pattern.
