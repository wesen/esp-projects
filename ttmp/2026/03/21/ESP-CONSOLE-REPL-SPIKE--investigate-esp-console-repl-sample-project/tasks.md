# Tasks

## TODO

### Phase 1: Scaffolding

- [x] Choose the new project directory name under `projects/` (`console_repl_lab` unless renamed)
- [x] Create the new ESP-IDF project skeleton as a sibling of `hello_world`
- [x] Add top-level `CMakeLists.txt` using the standard ESP-IDF project pattern
- [x] Add `main/CMakeLists.txt` that registers only local sources
- [x] Add a minimal README for the new sample project
- [x] Set project assumptions explicitly for `ESP32-S3`
- [x] Confirm the new project does not reference `esp-idf/examples/...` through `EXTRA_COMPONENT_DIRS`
- [x] Run `idf.py reconfigure` successfully in the new project

### Phase 2: Core REPL

- [x] Implement `app_main()` using `esp_console_repl` helper APIs
- [x] Set the REPL prompt string and max command line length
- [x] Register the built-in `help` command
- [x] Add a local command module header/source pair
- [x] Implement a `hello` command
- [x] Implement a `free` command that reports free heap
- [x] Implement an `echo` command for simple argv experimentation
- [x] Register all local commands during startup
- [x] Make the REPL appear in the same working monitor flow currently used on `/dev/cu.usbmodem2101`

### Phase 3: Build and runtime validation

- [x] Build the new project successfully with the local ESP-IDF setup
- [x] Flash the firmware to the target board
- [x] Confirm the ESP32-S3 board boots into the REPL prompt
- [ ] Run `help` and verify command listing
- [ ] Run `hello` and verify expected output
- [ ] Run `free` and verify heap output
- [ ] Run `echo` with multiple arguments and verify parsing behavior
- [ ] Verify unknown-command handling is clear and non-fatal
- [ ] Reboot and confirm the REPL starts again cleanly

### Phase 4: Project hygiene

- [x] Add `sdkconfig.defaults` only if required by observed build or runtime behavior
- [x] Document target, build, flash, and monitor commands in the project README
- [x] Document the expected monitor port workflow on `/dev/cu.usbmodem2101`
- [x] Document the initial command set in the project README
- [x] Decide whether the new project should keep a `2MB` image layout or be configured for the board's detected `8MB` flash
- [x] Decide whether the first version should remain raw-argv based or introduce argtable for one command
- [ ] Check the git worktree for generated artifacts that should not be committed

### Phase 5: Optional enhancements

- [ ] Decide whether command history in flash is needed for the first iteration after the base REPL is working
- [ ] If history is needed, add a custom partition table and FAT-backed history storage
- [ ] If diagnostics are needed, add a minimal local system-command subset
- [ ] If the hardware setup warrants it, evaluate a USB console transport variant
- [ ] If automation becomes useful, evaluate a second UART-based harness inspired by `uart_repl`

## Notes

- The first implementation should optimize for a clean local sample, not for feature parity with `esp-idf/examples/system/console/advanced`.
- Keep the first version aligned with the current working ESP32-S3 monitor workflow and local-command only unless hardware or workflow constraints force a broader scope.
- Do not add flash-backed history until the flash-size assumptions for the new project are explicit.
- First code commit: `ed5c426` (`feat(console): add minimal REPL sample project`)
- Second code commit: `786dead` (`fix(console): use usb serial jtag repl`)
- Hardware status: flashed successfully, board boots successfully, REPL prompt is visible on `/dev/cu.usbmodem2101`
- Remaining validation gap: command-response capture from the automation harness is still inconclusive
