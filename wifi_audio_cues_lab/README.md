| Supported Targets | ESP32-S3 |
| ----------------- | -------- |

# Wi-Fi Audio Cues Lab

ESP-IDF sample project for configuring Wi-Fi from the console REPL and playing
short audio cues for boot and Wi-Fi connection outcomes on the local AtomS3R
Chatbot kit.

## Goals

- reuse the working helper-based REPL and Wi-Fi lab flow
- keep Wi-Fi commands namespaced and testable from the REPL
- vendor the minimum audio support needed for the Atom EchoS3R hardware
- keep cue definitions data-driven so note timing is easy to retune

## Status

Core implementation is in place, `idf.py reconfigure build` passes on ESP-IDF
v5.1, and the board-level audio path has now been validated on hardware.

Current coverage:
- vendored ES8311 codec bring-up for the Atom EchoS3R speaker path
- queued cue playback with pending-only deduplication
- boot, Wi-Fi success, and Wi-Fi failure cue wiring
- manual REPL cue commands for bring-up
- working `audio_diag` and `tone` commands for backend validation
- cue retuning based on live device feedback so boot, success, and failure are
  audibly distinct

Remaining validation:
- queued back-to-back cue behavior on the device
- failure cue behavior for real Wi-Fi join failures
