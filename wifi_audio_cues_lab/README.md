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

Scaffold in progress.
