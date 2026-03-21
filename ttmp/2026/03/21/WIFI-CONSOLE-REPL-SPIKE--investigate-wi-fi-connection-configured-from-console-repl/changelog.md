# Changelog

## 2026-03-21

- Initial workspace created
- Added design analysis for a REPL-managed Wi-Fi station project using
  `console_repl_lab` plus ESP-IDF console and Wi-Fi examples as references
- Resolved initial open questions:
  include scan in the first version, keep credentials RAM-only for now, use
  namespaced commands, and keep reconnect behavior conservative
- Locked the project name to `wifi_repl_lab` and expanded the ticket into
  phased implementation tasks
- Implemented `wifi_repl_lab` with helper-based REPL startup, a Wi-Fi manager,
  and the initial command set:
  `wifi_scan`, `wifi_join`, `wifi_status`, `wifi_disconnect`
- Built the project successfully for `esp32s3` with the current `2MB` image
  layout
- Added a project playbook documenting setup, command usage, and
  `sdkconfig.defaults` regeneration behavior
