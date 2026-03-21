---
Title: Wi-Fi REPL configuration analysis
Ticket: WIFI-CONSOLE-REPL-SPIKE
Status: active
Topics:
    - embedded
    - wifi
DocType: design-doc
Intent: long-term
Owners: []
RelatedFiles:
    - Path: ../../../../../../../esp-idf/examples/provisioning/wifi_prov_mgr/main/app_main.c
      Note: Provisioning manager reference used as a contrast case rather than the starting point
    - Path: ../../../../../../../esp-idf/examples/system/console/advanced/components/cmd_wifi/cmd_wifi.c
      Note: Minimal console-side Wi-Fi join command with argtable and RAM storage
    - Path: ../../../../../../../esp-idf/examples/system/console/basic/main/console_example_main.c
      Note: Helper-based console REPL reference with pluggable command registration
    - Path: ../../../../../../../esp-idf/examples/wifi/getting_started/station/main/station_example_main.c
      Note: Canonical Wi-Fi station init and event lifecycle
    - Path: ../../../../../../../esp-idf/examples/wifi/iperf/main/cmd_wifi.c
      Note: Richer scan and query command patterns for future Wi-Fi REPL commands
    - Path: console_repl_lab/PLAYBOOK.md
      Note: Current working REPL setup
    - Path: console_repl_lab/main/repl_main.c
      Note: Validated helper REPL startup and USB Serial/JTAG transport selection
    - Path: wifi_repl_lab/PLAYBOOK.md
      Note: Operational bring-up and usage guide for the implemented project
    - Path: wifi_repl_lab/main/cmd_wifi_lab.c
      Note: Implemented the initial namespaced REPL command set
    - Path: wifi_repl_lab/main/repl_main.c
      Note: Implemented helper REPL startup for the Wi-Fi lab
    - Path: wifi_repl_lab/main/wifi_manager.c
      Note: Implemented Wi-Fi lifecycle
ExternalSources: []
Summary: |
    Analysis of how to build a new ESP-IDF sample project where Wi-Fi station credentials are provided and managed from a console REPL, using `console_repl_lab` and relevant ESP-IDF examples as references.
LastUpdated: 2026-03-21T13:52:00-07:00
WhatFor: |
    Decide the scope, architecture, command model, and reference sources for a Wi-Fi station project configured through the REPL.
WhenToUse: Use this when starting implementation of the Wi-Fi REPL project or when reviewing why a small REPL-managed station design was chosen over heavier provisioning approaches.
---



# Wi-Fi REPL configuration analysis

## Executive Summary

The next project should be a new sibling to `console_repl_lab`, not an
expansion of it. The chosen shape is a small `wifi_repl_lab` project that keeps
the helper-based REPL startup and USB Serial/JTAG console path we already
validated, then layers in a focused Wi-Fi station manager plus a few REPL
commands for runtime configuration.

The most relevant ESP-IDF references are:
- `console_repl_lab` for the current working board, transport, and helper REPL pattern
- `examples/wifi/getting_started/station` for Wi-Fi STA lifecycle and event handling
- `examples/system/console/advanced/components/cmd_wifi` for console argument parsing and a REPL `join` command
- `examples/wifi/iperf/main/cmd_wifi.c` for scan and query command ideas

The provisioning manager example is useful only as a contrast case. It solves a
different problem: phone- or host-assisted provisioning over BLE or SoftAP with
security, QR codes, and a protocol layer. That is more complex than needed for
"configure Wi-Fi from the local REPL."

## Problem Statement

We now have a working minimal console REPL on the local ESP32-S3 board, but it
does not manage any device configuration beyond trivial toy commands. The next
goal is a sample project where Wi-Fi credentials are supplied from the REPL
instead of being compiled into Kconfig or delivered by an external provisioning
workflow.

This project needs to answer several design questions:
- how to keep the REPL transport aligned with the working ESP32-S3 USB Serial/JTAG setup
- how to initialize Wi-Fi once and manage connection state cleanly from commands
- whether credentials should live only in RAM or also be persisted
- how much command surface belongs in the first version

The implementation should stay small enough to be understandable as a lab
project, not turn immediately into a production provisioning framework.

## Proposed Solution

Create a new project under `projects/` named `wifi_repl_lab` with a structure like:

```text
wifi_repl_lab/
├── CMakeLists.txt
├── README.md
├── sdkconfig.defaults
└── main/
    ├── CMakeLists.txt
    ├── repl_main.c
    ├── wifi_manager.c
    ├── wifi_manager.h
    ├── cmd_wifi_lab.c
    └── cmd_wifi_lab.h
```

Recommended behavior:

1. Keep the REPL startup model from `console_repl_lab`
- use `esp_console_repl` helper APIs
- keep `USB Serial/JTAG` as the primary console transport
- keep the board assumptions local to `sdkconfig.defaults`

2. Move Wi-Fi logic into a small manager module
- initialize `esp_netif`, the default event loop, and Wi-Fi only once
- create the STA netif and register event handlers
- expose functions such as:
  - `wifi_manager_init()`
  - `wifi_manager_set_credentials(...)`
  - `wifi_manager_connect(timeout_ms)`
  - `wifi_manager_disconnect()`
  - `wifi_manager_status(...)`
  - `wifi_manager_scan(...)`

3. Start with a deliberately small command set
- `wifi_join <ssid> [pass]`
  one-shot set credentials and connect
- `wifi_scan`
  scan visible APs before attempting a join
- `wifi_status`
  print mode, connection state, SSID, and IP if connected
- `wifi_disconnect`
  disconnect the station cleanly

4. Keep persistence explicit, not implicit
- first version should use RAM-backed Wi-Fi config for operational clarity
- if persistence is added, use a separate command path like `wifi_save`,
  `wifi_load`, or `wifi_clear`
- avoid silently persisting credentials just because `esp_wifi_set_config()`
  was called

This gives a project that is still easy to reason about from the console, while
being meaningfully more useful than `console_repl_lab`.

## Design Decisions

### 1. Build a new project instead of extending `console_repl_lab`

Rationale:
- `console_repl_lab` is still valuable as the minimal reference
- adding Wi-Fi state management, scan output, and credential handling would
  blur the boundary between "minimal console lab" and "Wi-Fi REPL lab"
- a second project makes the progression explicit

### 2. Reuse the helper REPL API, not the manual `linenoise` main loop

Rationale:
- the helper REPL flow already works on the current board and transport
- it is smaller than the full `advanced` console main loop
- it avoids dragging in the advanced example's UART-specific assumptions

### 3. Treat `examples/wifi/getting_started/station` as the lifecycle reference

Rationale:
- it shows the canonical pieces for STA mode:
  `esp_netif_init()`, event loop creation, default STA netif, Wi-Fi init,
  event handlers, `esp_wifi_set_mode()`, `esp_wifi_set_config()`, and
  `esp_wifi_start()`
- its main weakness for this project is that SSID and password come from Kconfig
  rather than runtime input

### 4. Treat `advanced/components/cmd_wifi` as the command-shape reference

Rationale:
- it shows a minimal REPL `join` command with `argtable3`
- it initializes Wi-Fi lazily and uses `WIFI_STORAGE_RAM`
- it is close to the desired project in spirit: connect to an AP from a shell

Weaknesses to avoid:
- unconditional reconnect-on-disconnect is too blunt for a lab project
- it only exposes `join`, which is not enough for inspection and debugging

### 5. Treat `wifi/iperf/main/cmd_wifi.c` as a source of ideas, not a template

Rationale:
- it provides scan, AP, query, and richer station flows
- it demonstrates how to structure multiple Wi-Fi console commands

Why not copy it:
- it is much larger than needed
- it mixes Wi-Fi connection concerns with throughput testing and protocol
  configuration
- it would make the sample harder to understand

### 6. Do not use `wifi_prov_mgr` as the starting implementation

Rationale:
- provisioning manager is built for external transport-driven onboarding
- it introduces additional systems:
  protocomm, security versions, BLE/SoftAP transport selection, QR flows, and
  retained provisioning state
- it solves a broader product problem than the current ticket requires

It is still useful as a future reference if the REPL-based lab later evolves
into a more production-like credential flow.

### 7. Keep the existing board and image assumptions unless the user changes them

Rationale:
- current working console path is on the ESP32-S3 over `/dev/cu.usbmodem2101`
- the current lab flow is already documented and validated there
- the existing `2MB` image header choice is conservative and already accepted in
  this workspace

## Alternatives Considered

### Alternative A: Add Wi-Fi commands directly into `console_repl_lab`

Rejected for now because:
- it would erase the value of that project as the smallest possible REPL sample
- the Wi-Fi design deserves its own ticket, docs, and implementation trail

### Alternative B: Use `system/console/advanced` as the direct project base

Rejected because:
- the main loop is more complex than needed
- the example is explicitly incompatible with USB Serial/JTAG in its default form
- it is shaped around UART line-editing behavior rather than the already-working
  helper REPL path

### Alternative C: Use `wifi/getting_started/station` and bolt a console on top

Rejected because:
- it starts from compile-time credentials, which is the opposite of the new goal
- it gives the right Wi-Fi lifecycle but not the right command architecture

### Alternative D: Use `wifi_prov_mgr` as the project foundation

Rejected because:
- it is provisioning-first, not REPL-first
- it would force external transport and security choices that are unnecessary
  for local interactive configuration

## Implementation Plan

### Phase 1: Project scaffold

- create `wifi_repl_lab/` as a new sibling project
- copy the validated REPL transport setup from `console_repl_lab`
- keep `ESP32-S3`, `2MB`, and `USB Serial/JTAG` in `sdkconfig.defaults`

Exit criteria:
- project builds
- monitor shows a prompt on the current USB path

### Phase 2: Wi-Fi manager layer

- add `wifi_manager.c/h`
- implement one-time init for netif, event loop, and Wi-Fi
- implement connection-state tracking with event bits and a small status struct

Exit criteria:
- code can connect and disconnect without console glue

### Phase 3: REPL commands

- add a first set of commands:
  - `wifi_join <ssid> [pass]`
  - `wifi_scan`
  - `wifi_status`
  - `wifi_disconnect`

Exit criteria:
- visible APs can be scanned from the REPL
- credentials can be entered at the REPL
- connection success or failure is visible in command output
- IP information is visible after connect

### Phase 4: Documentation and validation

- add a project playbook similar in quality to `console_repl_lab/PLAYBOOK.md`
- document the difference between source-controlled defaults and generated config
- verify on the local ESP32-S3 board

Exit criteria:
- bring-up steps are reproducible from docs alone

### Phase 5: Optional follow-on work

- add explicit credential persistence commands backed by NVS
- add scan filtering or richer status output
- add reconnect policy controls instead of hard-coded behavior

### Phase 6: Explicit NVS-backed persistence

- keep `esp_wifi_set_storage(WIFI_STORAGE_RAM)` as-is
- add an application-owned NVS namespace such as `wifi_repl`
- store:
  - `version`
  - `ssid`
  - `password`
  - `auto_connect`
- add persistence APIs to `wifi_manager.c/h`, for example:
  - `wifi_manager_save_profile()`
  - `wifi_manager_load_profile(bool *loaded)`
  - `wifi_manager_clear_profile()`
  - `wifi_manager_set_autoconnect(bool enabled)`
  - `wifi_manager_get_autoconnect(bool *enabled)`
- add REPL commands:
  - `wifi_save`
  - `wifi_load`
  - `wifi_clear`
  - `wifi_autoconnect on|off`
- on boot:
  - initialize NVS as today
  - try loading the saved profile
  - if a saved profile exists and `auto_connect` is enabled, call
    `wifi_manager_connect(...)`
  - otherwise keep the credentials available but do not connect automatically

Exit criteria:
- credentials can be explicitly saved, loaded, and cleared
- saved credentials survive reset
- boot auto-connect is opt-in and visible in logs

## Persistence Plan

### Recommendation

Use explicit application-managed persistence in NVS. Do not switch the Wi-Fi
driver to `WIFI_STORAGE_FLASH`.

### Why

- it keeps persistence behavior visible in the app instead of hidden behind
  `esp_wifi_set_config()`
- it gives the REPL precise user-facing semantics: save, load, clear,
  autoconnect
- it leaves room for future schema changes because the app owns the stored
  format

### Data model

Recommended NVS namespace:
- `wifi_repl`

Recommended keys:
- `version`
  schema version for future migrations
- `ssid`
  saved SSID
- `password`
  saved passphrase
- `auto_connect`
  whether boot should automatically connect using the saved profile

### Code shape

Recommended file changes:
- `wifi_repl_lab/main/wifi_manager.h`
  add persistence API declarations
- `wifi_repl_lab/main/wifi_manager.c`
  add NVS save/load/clear helpers and boot-load logic
- `wifi_repl_lab/main/cmd_wifi_lab.c`
  add `wifi_save`, `wifi_load`, `wifi_clear`, `wifi_autoconnect`
- `wifi_repl_lab/main/repl_main.c`
  keep startup small; call into manager init/load flow rather than embedding
  NVS policy there

Recommended internal split in `wifi_manager.c`:
- runtime state:
  current in-RAM SSID/password/status
- persisted profile:
  read and write through dedicated helper functions

This keeps the current lab behavior intact while making persistence explicit.

### Boot behavior

Recommended startup order:

1. `nvs_flash_init()`
2. `wifi_manager_init()`
3. `wifi_manager_load_profile(&loaded)`
4. if `loaded && auto_connect`, start connect flow
5. otherwise start REPL without connecting

Recommended logging:
- `saved Wi-Fi profile loaded`
- `boot auto-connect enabled`
- `boot auto-connect disabled`
- `no saved Wi-Fi profile`

### REPL behavior

Recommended semantics:
- `wifi_join`
  updates only in-RAM credentials and connects
- `wifi_save`
  saves the current in-RAM credentials to NVS
- `wifi_load`
  loads saved credentials into RAM without automatically connecting unless the
  command is explicitly designed to do so
- `wifi_clear`
  removes saved credentials from NVS and clears `auto_connect`
- `wifi_autoconnect on|off`
  changes the persisted boot behavior

This avoids surprising side effects.

### Security note

Persisting the password in NVS is practical for a lab project, but it is still
device-side secret storage in flash. For anything stronger than lab use, treat
NVS encryption or flash encryption as part of the design.

## Decisions Locked In

1. Project name: `wifi_repl_lab`

2. Include `wifi_scan` in the first version so the user can inspect available
   networks before joining.

3. Do not persist credentials in the first version. Keep runtime Wi-Fi config in
   RAM until there is a specific reason to add save/load behavior.

4. Use namespaced commands such as `wifi_join`, `wifi_scan`, `wifi_status`, and
   `wifi_disconnect` to avoid collisions as the lab grows.

5. Keep reconnect behavior conservative by default:
   reconnect only during an active connect flow, not forever after every drop.

6. When persistence is added, use explicit NVS-backed save/load/clear behavior
   owned by the app, not implicit driver-managed flash storage.

## References

- `console_repl_lab` in `projects/`
- ESP-IDF console basic example
- ESP-IDF console advanced example, especially `components/cmd_wifi`
- ESP-IDF Wi-Fi station getting-started example
- ESP-IDF Wi-Fi iperf example, especially `cmd_wifi.c`
- ESP-IDF Wi-Fi provisioning manager example as a contrast case
