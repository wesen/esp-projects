---
Title: esp_console REPL sample project analysis
Ticket: ESP-CONSOLE-REPL-SPIKE
Status: active
Topics:
    - embedded
DocType: design-doc
Intent: long-term
Owners: []
RelatedFiles:
    - /Users/kball/git/embedded/esp/projects/hello_world/CMakeLists.txt
    - /Users/kball/git/embedded/esp/projects/hello_world/main/hello_world_main.c
    - /Users/kball/git/embedded/esp/esp-idf/examples/system/console/basic/CMakeLists.txt
    - /Users/kball/git/embedded/esp/esp-idf/examples/system/console/basic/main/console_example_main.c
    - /Users/kball/git/embedded/esp/esp-idf/examples/system/console/advanced/main/console_example_main.c
    - /Users/kball/git/embedded/esp/esp-idf/examples/peripherals/uart/uart_repl/main/uart_repl_example_main.c
ExternalSources: []
Summary: >
  Recommended shape and phased implementation plan for a local ESP-IDF sample
  project to experiment with esp_console REPL in the projects repo, updated
  for the current ESP32-S3 hardware and monitor workflow.
LastUpdated: 2026-03-21T12:56:00-07:00
WhatFor: >
  Define the simplest useful sample project for learning and extending the
  esp_console REPL without copying unnecessary example complexity.
WhenToUse: >
  Use this before creating a new console-focused sample project under
  projects/ or when deciding whether to use the helper REPL API or the
  lower-level manual console loop.
---

# esp_console REPL sample project analysis

## Executive Summary

The cleanest sample project in `projects/` is a new sibling project, not a modification of `hello_world`.
It should follow the standard ESP-IDF project layout used by `hello_world`, but use the `esp_console_repl`
helper API from `examples/system/console/basic` for the runtime setup.

The first iteration should stay deliberately small:

- ESP32-S3-targeted REPL using the same serial monitor workflow that currently works on `/dev/cu.usbmodem2101`
- built-in `help` plus 2-3 tiny custom commands
- no Wi-Fi, no NVS command suite, and no flash-backed command history yet

That gives a low-friction sandbox for experimentation while avoiding the hidden coupling in Espressif's
`basic` example, which reuses command components from `examples/system/console/advanced/components`.

## Hardware Context

The current device and monitor output establish the working baseline for this project:

- chip family: `ESP32-S3`
- chip revision: `v0.2`
- monitor transport in use today: `/dev/cu.usbmodem2101` at `115200`
- current local build target: `esp32s3`
- current image header flash size: `2MB`
- detected physical flash size reported at boot: `8MB`

Two practical consequences follow from this:

1. The sample project should default to `ESP32-S3` assumptions in its README and validation steps.
2. We should avoid introducing custom partition tables until the base REPL works, because the current
   project configuration is still using a conservative `2MB` image layout despite the chip reporting `8MB`.

## Problem Statement

We want a project inside `projects/` that is easy to build and modify while learning `esp_console`.
The existing `hello_world` project proves the toolchain works, but it does not exercise REPL setup,
command registration, or console transport configuration.

The `esp-idf` examples show several ways to build a console, but they optimize for demonstration breadth,
not for a clean local experimentation repo:

- `system/console/basic` has the best startup path, but borrows command components from another example
- `system/console/advanced` is more customizable, but includes more initialization and maintenance overhead
- `advanced_usb_cdc` changes transport details and narrows target support
- `uart_repl` is specialized for a dual-UART test arrangement rather than normal interactive use

The analysis needs to identify the minimal project shape that keeps the learning surface small.

## Proposed Solution

Create a new project under `projects/`, for example `console_repl_lab/`, with a standard ESP-IDF layout:

```text
console_repl_lab/
├── CMakeLists.txt
├── README.md
├── sdkconfig.defaults
└── main/
    ├── CMakeLists.txt
    ├── repl_main.c
    ├── cmd_experiment.c
    └── cmd_experiment.h
```

The project should look like `hello_world` at the build-system level:

- top-level `CMakeLists.txt` includes `$ENV{IDF_PATH}/tools/cmake/project.cmake`
- `main/CMakeLists.txt` registers local sources
- no dependency on `EXTRA_COMPONENT_DIRS` pointing into `esp-idf/examples/...`

The runtime flow should follow the `basic` console example:

1. initialize NVS if needed by the console stack or future commands
2. create `esp_console_repl_config_t` with a simple prompt and a manageable max line length
3. register `help` plus a very small local command set
4. create the REPL with `esp_console_new_repl_uart(...)`
5. start it with `esp_console_start_repl(...)`

Recommended first commands:

- `hello`: confirms custom command registration works
- `free`: prints heap size, modeled after `cmd_system`
- `echo`: useful for testing tokenization and argument handling

For the first pass, keep all commands local. If the project later grows, move them into a local
`components/` or `main/` command module structure.

## Design Decisions

### Use `basic` as the architectural baseline

`examples/system/console/basic/main/console_example_main.c` is the best starting point because it uses
the higher-level REPL helper functions:

- `esp_console_new_repl_uart`
- `esp_console_new_repl_usb_cdc`
- `esp_console_new_repl_usb_serial_jtag`
- `esp_console_start_repl`

This removes the need to manually configure linenoise, UART VFS integration, and the explicit read/eval loop
unless we actually need that control.

### Do not inherit `basic` example's cross-example component reuse

`examples/system/console/basic/CMakeLists.txt` sets:

```cmake
set(EXTRA_COMPONENT_DIRS $ENV{IDF_PATH}/examples/system/console/advanced/components)
```

That makes the example look self-contained when it is not. For a local project in `projects/`, that is the
wrong dependency shape. The sample should own its commands directly instead of depending on an example
directory inside the SDK checkout.

### Start with the existing serial monitor workflow

The current board is already communicating successfully through `idf.py monitor` on `/dev/cu.usbmodem2101`
at `115200`. That working path matters more than matching a specific transport name from the ESP-IDF examples.

For the first sample, the requirement is:

- the REPL must appear in the same monitor workflow that already works for `hello_world`

That keeps board bring-up risk low. Internally, this may correspond to the default console configuration for
the project and target, but the design goal is operational continuity: same board, same port, same monitor flow.

### Do not optimize for USB CDC yet

The `advanced_usb_cdc` example remains a useful reference, but it is not the right default for this setup.
The current workflow already reaches the chip reliably, so the project should avoid transport churn until the
REPL itself is proven.

### Defer flash-backed history until flash sizing is cleaned up

Flash-backed history in both console examples requires:

- a FAT partition named `storage`
- custom partition table setup
- filesystem mount logic

This is useful, but not necessary for the first experiment loop. In this environment there is an additional
risk: the boot log shows the chip detects `8MB` flash while the current image header is configured for `2MB`.
That mismatch is not fatal for the current sample, but it is a bad moment to introduce storage-related changes.

The right sequence is:

1. get the REPL working on the existing simple partition layout
2. confirm whether the new project should continue using a conservative `2MB` layout or be updated to match the board
3. only then consider history storage

### Prefer a sibling project over modifying `hello_world`

`hello_world` is currently a clean baseline example. Keeping it intact preserves a known-good reference while
the new REPL sample evolves independently.

## Alternatives Considered

### Copy `examples/system/console/advanced` directly

Pros:

- full manual control over console initialization
- rich sample command set already available

Cons:

- more code than needed for a first experiment
- manual linenoise loop obscures the minimum viable path
- easier to cargo-cult complexity we may not need

Decision: not the best first implementation, but a good second reference if we need custom behavior.

### Copy `examples/system/console/basic` exactly

Pros:

- smallest amount of REPL bootstrap code

Cons:

- hidden dependency on `advanced/components`
- drags in larger system, Wi-Fi, and NVS command surface than necessary

Decision: use as a conceptual template, not as a direct copy.

### Base the sample on `advanced_usb_cdc`

Pros:

- useful for boards where USB CDC is the desired console path

Cons:

- narrower hardware applicability
- adds transport-specific setup early

Decision: defer until transport requirements are clearer.

### Base the sample on `uart_repl`

Pros:

- good reference for non-default UART routing and automated command injection

Cons:

- specialized for a two-UART test harness
- not the normal interactive developer workflow

Decision: keep as a reference for future automation or secondary UART experiments, not for the initial sample.

## Implementation Plan

### Phase 1: Project scaffolding

1. Create a new sibling project in `projects/`, tentatively `console_repl_lab/`.
2. Copy the minimal ESP-IDF project skeleton from `hello_world`:
   top-level `CMakeLists.txt`, `main/CMakeLists.txt`, and README structure.
3. Remove any accidental dependence on files under `esp-idf/examples/...`.
4. Set the project target and README assumptions explicitly for `ESP32-S3`.
5. Decide whether to commit a minimal `sdkconfig.defaults` immediately or only after the first successful build.

Exit criteria:

- new project directory exists
- `idf.py reconfigure` succeeds
- build graph only references local project files plus normal ESP-IDF components
- project assumptions match the current board and port workflow

### Phase 2: Minimum viable REPL

1. Implement `app_main()` using the `esp_console_repl` helper path from the `basic` example.
2. Set a clear prompt string such as `repl>`.
3. Register the built-in help command.
4. Create one local command module and register at least:
   `hello`, `free`, and `echo`.
5. Make the REPL appear in the same serial monitor flow currently used by `hello_world`.

Exit criteria:

- firmware builds cleanly
- device boots into the REPL
- `help` lists local commands
- each custom command runs successfully from the monitor

### Phase 3: Developer usability

1. Confirm the main task stack size is sufficient for console startup and command execution.
2. Add `sdkconfig.defaults` entries only for settings proven necessary during build or runtime.
3. Write a short README covering:
   prerequisites, target, build, flash, monitor port, and expected sample commands.
4. Record the current flash-size mismatch and decide whether the new project should keep a `2MB` image layout or
   be configured for the actual board flash size.
5. Decide whether `echo` should stay a raw argv demo or evolve into an argtable-based example.

Exit criteria:

- a new user can build and run the project from the README
- no unexplained menuconfig dependency remains
- console startup and command execution are stable across resets
- flash-size assumptions for the new project are explicit

### Phase 4: Validation and regression checks

1. Validate monitor behavior on the actual ESP32-S3 board using `/dev/cu.usbmodem2101`.
2. Check line ending behavior and prompt readability in `idf.py monitor`.
3. Verify unknown-command behavior and command return-code handling.
4. Reboot the board and confirm the REPL comes back reliably.
5. Confirm boot logs identify the new project correctly and do not introduce new partition or flash warnings.

Exit criteria:

- prompt is usable in the normal monitor flow
- error paths are understandable
- boot-to-REPL flow is repeatable

### Phase 5: Optional follow-on enhancements

1. Add flash-backed history only if the experiment loop needs it.
2. Add a local `cmd_system` subset if common diagnostics become repetitive.
3. Add a USB transport variant only if the target board makes UART less practical.
4. Consider a second example or test harness inspired by `uart_repl` if automated command injection becomes useful.

Exit criteria:

- each enhancement is justified by a concrete workflow need, not by example parity with `esp-idf`

### Recommended execution order

1. Scaffolding
2. Minimum viable REPL
3. Readme and config cleanup
4. Manual validation on hardware
5. Optional enhancements

### Scope guardrails

- Do not copy the full `advanced` example command suite into the first version.
- Do not introduce Wi-Fi, NVS shell commands, or custom partition tables in the first implementation.
- Do not change transport strategy before the current monitor-based workflow is proven with the REPL.

## Open Questions

1. Should the new project keep the current conservative `2MB` flash layout, or should it be updated to match the
   board's detected `8MB` flash size?
2. Do we want the first sample to remain purely local-command focused, or should it include a subset of
   Espressif's `cmd_system` commands from the start?
3. Is command history in flash important for the experiment workflow, or can it wait until after the base
   REPL is proven?
4. Should the project be a fresh directory such as `console_repl_lab`, or do you want it named to match a
   specific longer-term use case?

## References

- `projects/hello_world/CMakeLists.txt`
- `projects/hello_world/main/hello_world_main.c`
- `esp-idf/examples/system/console/basic/CMakeLists.txt`
- `esp-idf/examples/system/console/basic/main/console_example_main.c`
- `esp-idf/examples/system/console/advanced/main/console_example_main.c`
- `esp-idf/examples/system/console/advanced/components/cmd_system/cmd_system.c`
- `esp-idf/examples/system/console/advanced/components/cmd_nvs/cmd_nvs.c`
- `esp-idf/examples/system/console/advanced_usb_cdc/main/console_usb_example_main.c`
- `esp-idf/examples/peripherals/uart/uart_repl/main/uart_repl_example_main.c`
