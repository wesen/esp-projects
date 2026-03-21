# Changelog

## 2026-03-21

- Initial workspace created
- Initialized docmgr in `projects`, created the REPL investigation ticket, and reviewed `esp-idf` console examples to define the likely sample-project shape.

## 2026-03-21

Expanded the REPL spike ticket into a phased implementation plan and replaced the vague TODOs with a detailed execution checklist.

## 2026-03-21

Recorded the first implementation step: created `console_repl_lab`, built the minimal ESP32-S3 REPL sample successfully with a `2MB` image layout, and committed it as `ed5c426`.

## 2026-03-21

Adjusted the project to use the ESP32-S3 USB serial/JTAG REPL path, reflashed the board successfully, confirmed boot plus prompt visibility on `/dev/cu.usbmodem2101`, and committed the transport fix as `786dead`.


## 2026-03-21

Updated the design and task plan with concrete hardware facts from the current board: ESP32-S3 target, working monitor path on /dev/cu.usbmodem2101, and the observed 2MB-vs-8MB flash sizing mismatch.
