# Tasks

## Done

- [x] Create ticket workspace for the Wi-Fi REPL investigation
- [x] Review `console_repl_lab` as the baseline local REPL pattern
- [x] Review ESP-IDF Wi-Fi and console examples for runtime Wi-Fi configuration patterns
- [x] Write analysis comparing small REPL-managed Wi-Fi against heavier provisioning approaches
- [x] Decide project name: `wifi_repl_lab`
- [x] Decide first-version behavior:
  include scan, no persistence yet, namespaced commands, conservative reconnect policy

## Phase 1: Project Scaffold

- [x] Create `wifi_repl_lab/` as a new sibling project under `projects/`
- [x] Add base files:
  `CMakeLists.txt`, `README.md`, `.gitignore`, `sdkconfig.defaults`
- [x] Add `main/` sources:
  `CMakeLists.txt`, `repl_main.c`, `wifi_manager.c`, `wifi_manager.h`,
  `cmd_wifi_lab.c`, `cmd_wifi_lab.h`
- [x] Copy the validated helper REPL startup pattern from `console_repl_lab`
- [x] Keep target and transport aligned with the current board:
  `ESP32-S3`, `2MB`, `USB Serial/JTAG`
- [x] Build the scaffold successfully

## Phase 2: Wi-Fi Manager

- [x] Implement one-time NVS initialization
- [x] Implement one-time `esp_netif` initialization
- [x] Implement default event loop creation
- [x] Create the default STA netif
- [x] Initialize Wi-Fi with `WIFI_INIT_CONFIG_DEFAULT()`
- [x] Register Wi-Fi and IP event handlers
- [x] Track connection state with event bits or equivalent state storage
- [x] Set Wi-Fi storage mode to RAM for the first version
- [x] Expose manager APIs for:
  init, scan, set credentials, connect with timeout, disconnect, status query

## Phase 3: REPL Commands

- [x] Implement `wifi_scan`
- [x] Implement `wifi_join <ssid> [pass]`
- [x] Implement `wifi_status`
- [x] Implement `wifi_disconnect`
- [x] Parse command arguments cleanly
- [x] Print connection success/failure clearly at the console
- [x] Print IP information clearly after successful connect

## Phase 4: Behavior Validation

- [ ] Confirm the project still reports `Console transport: USB Serial/JTAG`
- [ ] Confirm `wifi_scan` shows visible APs on the local board
- [ ] Confirm `wifi_join` can connect to a real AP
- [ ] Confirm `wifi_status` reports disconnected and connected states correctly
- [ ] Confirm `wifi_disconnect` cleanly drops the station connection
- [ ] Confirm credentials are not silently persisted across reflashes or resets
- [x] Confirm the project still builds after regenerating `sdkconfig`

## Phase 5: Documentation

- [x] Write a project playbook in `wifi_repl_lab/`
- [x] Document bring-up commands and expected monitor output
- [x] Document the `sdkconfig.defaults` versus `sdkconfig` regeneration rule
- [x] Document the first-version command set and expected outputs
- [x] Document known limits:
  RAM-only credentials, conservative reconnect behavior, no persistence yet

## Follow-On Work

- [x] Add NVS-backed persistence namespace and schema:
  `version`, `ssid`, `password`, `auto_connect`
- [x] Add `wifi_manager` persistence APIs:
  save, load, clear, set/get autoconnect
- [x] Add REPL commands:
  `wifi_save`, `wifi_load`, `wifi_clear`, `wifi_autoconnect on|off`
- [x] Add boot-time saved-profile load flow
- [x] Add optional boot auto-connect behavior driven by persisted config
- [ ] Validate that saved credentials survive reset
- [ ] Validate that `wifi_clear` removes the saved profile and disables auto-connect
- [ ] Add richer scan filtering or scan formatting if needed later
- [ ] Add reconnect policy controls if needed later
