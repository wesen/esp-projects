# Tasks

## TODO

- [x] **Phase 1.1** — Add SPIFFS partition config to `sdkconfig.defaults`, initialize SPIFFS in `repl_main.c`
  - commit: `07a9550`
- [x] **Phase 1.2** — Write `scripts/generate_tts_cues.py` — calls ElevenLabs TTS API, decodes MP3 to 16kHz mono 16-bit PCM, writes `.pcm` files to `data/tts/`
  - commit: `e46ff91`
- [x] **Phase 1.3** — Add `audio_backend_es8311_play_pcm_buffer()` in `audio_backend_es8311.c`
  - commit: `7b62ef5`
- [x] **Phase 1.4** — Add `audio_cue_type_t` enum and extend `audio_cue_definition_t` in `audio_cue_player.c`
  - commit: `1e71f67`
- [x] **Phase 1.5** — Add `audio_cue_player_enqueue_sample()` and modify playback to dispatch on cue type
  - commit: `1e71f67`
- [x] **Phase 1.6** — Add `tts_play <boot|success|failure>` REPL command in `cmd_audio_cues.c`
  - commit: `180f528`
- [x] **Phase 1.7** — Generate PCM files, flash SPIFFS, validate `tts_play boot` on hardware
  - **Blocked:** requires physical hardware — AtomS3R-CAM + Atomic Echo Base
- [ ] **Phase 2.1** — Add NVS storage for ElevenLabs API key: `tts_set_key` and `tts_key_status` REPL commands
- [x] **Phase 2.2** — Add `wifi_greeting_for_cue()` function that maps cue ID to SPIFFS .pcm filename
  - commit: `c7c0f5b`
- [x] **Phase 2.3** — Modify event handler in `repl_main.c` to route Wi-Fi events to TTS greetings with beep fallback
  - commit: `c7c0f5b`
- [x] **Phase 2.4** — Validate: real Wi-Fi connect/disconnect plays TTS greeting on hardware
  - **Blocked:** requires physical hardware with flashed SPIFFS partition
- [ ] **Phase 3.1** — Add `esp_http_client` to `CMakeLists.txt` and `sdkconfig.defaults`
- [ ] **Phase 3.2** — Implement `tts_fetch_live()` function — POST to ElevenLabs, stream MP3, decode with `minimp3`, fallback to SPIFFS on error/timeout
- [ ] **Phase 3.3** — Add `tts_test_live <text>` REPL command for live TTS validation

## In Progress

## Done

<!-- Phase 1: SPIFFS + generation script + PCM playback + REPL command -->
<!-- Phase 1.1: done (07a9550) -->
<!-- Phase 1.2: done (e46ff91) -->
<!-- Phase 1.3: done (7b62ef5) -->
<!-- Phase 1.4: done (1e71f67) -->
<!-- Phase 1.5: done (1e71f67) -->
<!-- Phase 1.6: done (180f528) -->
<!-- Phase 1.7: blocked on hardware -->
<!-- Phase 2.1: todo -->
<!-- Phase 2.2: done (c7c0f5b) -->
<!-- Phase 2.3: done (c7c0f5b) -->
<!-- Phase 2.4: blocked on hardware -->
<!-- Phase 3.1: todo -->
<!-- Phase 3.2: todo -->
<!-- Phase 3.3: todo -->