---
Title: Diary
Ticket: WIFI-CONSOLE-REPL-SPIKE
Status: active
Topics:
    - embedded
    - wifi
DocType: reference
Intent: long-term
Owners: []
RelatedFiles:
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/.gitignore
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/CMakeLists.txt
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/PLAYBOOK.md
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/README.md
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/sdkconfig.defaults
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/main/repl_main.c
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/main/wifi_manager.c
    - /Users/kball/git/embedded/esp/projects/wifi_repl_lab/main/cmd_wifi_lab.c
ExternalSources: []
Summary: >
  Step-by-step implementation diary for building `wifi_repl_lab`, a console
  REPL project that configures Wi-Fi station connectivity on the local ESP32-S3.
LastUpdated: 2026-03-21T14:15:00-07:00
WhatFor: >
  Record implementation sequence, design corrections, validation work, and
  commit history for the Wi-Fi REPL project.
WhenToUse: >
  Use this to continue the work, review what changed, or audit why the Wi-Fi
  REPL project is shaped the way it is.
---

# Diary

## Goal

Capture the implementation work for `wifi_repl_lab` in small, reviewable
steps, including failures and build corrections.

## Context

The user asked to implement the new Wi-Fi REPL project, keep a diary, and
commit incrementally while the work progresses.

## Quick Reference

### Step 1: Scaffold `wifi_repl_lab` and implement the first Wi-Fi command set

The first implementation step creates the new sibling project, keeps the
validated helper REPL startup from `console_repl_lab`, and adds the first pass
of the Wi-Fi manager and namespaced commands.

### Prompt Context

**User prompt (verbatim):** "Implement. Keep a diary and commit as you go."

**Assistant interpretation:** Build the `wifi_repl_lab` project now, document the work in the ticket diary, and use focused commits as implementation progresses.

**Inferred user intent:** Turn the Wi-Fi REPL ticket into a working project rather than leaving it as analysis only.

**Commit (code):** `578d32b57b8d378ee28551b12be34e3295fbe6b6` — `feat(wifi): add Wi-Fi REPL lab project`; `441ceee633f83485f36ca25263d52a5a7832f487` — `feat(wifi): improve status and join output`

### What I did
- Created `wifi_repl_lab/` with the standard ESP-IDF project skeleton.
- Added `sdkconfig.defaults` for `ESP32-S3`, `2MB`, and USB Serial/JTAG console transport.
- Added `main/repl_main.c` using the helper REPL startup pattern already validated in `console_repl_lab`.
- Added `main/wifi_manager.c` and `main/wifi_manager.h` for Wi-Fi init, scan, connect, disconnect, and status queries.
- Added `main/cmd_wifi_lab.c` and `main/cmd_wifi_lab.h` for the first command set:
  `wifi_scan`, `wifi_join`, `wifi_status`, and `wifi_disconnect`.
- Adjusted `wifi_join` to print the acquired IPv4 address on success.
- Adjusted `wifi_status` to print readable Wi-Fi mode names instead of raw numeric mode values.
- Added this diary as a reference doc for the ticket.
- Ran:
  `source ../../esp-idf/export.sh >/dev/null && idf.py reconfigure && idf.py build`
- Re-ran:
  `source ../../esp-idf/export.sh >/dev/null && idf.py build`
  after the user-facing command-output polish.

### Why
- The project needs its own implementation history separate from the earlier console-only ticket.
- The smallest useful first version is a real Wi-Fi REPL, not another placeholder scaffold.

### What worked
- The overall project shape follows the already validated local REPL transport model.
- The command set now matches the decisions captured in the ticket analysis.
- The project builds successfully for `esp32s3`.
- The generated image uses `--flash_size 2MB`, which matches the current workspace choice.
- The initial Wi-Fi manager split kept REPL startup, command parsing, and Wi-Fi lifecycle concerns readable.

### What didn't work
- The first build failed with:
  `fatal error: esp_wifi_types_generic.h: No such file or directory`
- Fix applied:
  replace that include with `esp_wifi.h` and add `esp_check.h` for the
  `ESP_RETURN_ON_ERROR` helpers used in `wifi_manager.c`.
- The first user-facing pass left `wifi_join` and `wifi_status` a little too
  bare, so I added the follow-up polish commit to show acquired IP and readable
  mode strings.

### What I learned
- Keeping the Wi-Fi manager separate from command registration keeps the REPL entrypoint small.
- The helper REPL approach scales cleanly from a toy console to a meaningful
  Wi-Fi lab project without needing the heavier `linenoise` main loop.

### What was tricky to build
- Balancing a small first implementation with enough Wi-Fi lifecycle handling to make the commands meaningful.
- Choosing reconnect behavior that is useful during `wifi_join` without turning
  into an always-reconnect background policy.

### What warrants a second pair of eyes
- The reconnect behavior in the event handler, because that logic is easy to make too aggressive or too passive.
- The scan and connect flows, because they depend on the exact ESP-IDF Wi-Fi state machine.
- The choice to keep scan output printing inside `wifi_manager.c`, which is
  pragmatic for now but may become limiting if command output grows richer.

### What should be done in the future
- Validate the command behavior on hardware.

### Code review instructions
- Start with `wifi_repl_lab/main/repl_main.c`, `wifi_repl_lab/main/wifi_manager.c`, and `wifi_repl_lab/main/cmd_wifi_lab.c`.
- Validate with `source ../../esp-idf/export.sh >/dev/null && idf.py reconfigure && idf.py build` in `wifi_repl_lab/`.

### Technical details
- Prompt string is `wifi_repl> `.
- First command set is namespaced and RAM-only by design.
- Latest build result:
  `wifi_repl_lab.bin binary size 0xbe5e0 bytes`
- Current command set:
  `wifi_scan`, `wifi_join`, `wifi_status`, `wifi_disconnect`
