# Tasks

## TODO

- [x] **Phase 1.1** — Add `esp_vfs_spiffs.h` and SPIFFS partition config to `sdkconfig.defaults`, initialize SPIFFS in `repl_main.c`  
  - commit: `07a9550`
- [x] **Phase 1.2** — Write `scripts/generate_tts_cues.py` — calls ElevenLabs TTS API, decodes MP3 to 16kHz mono 16-bit PCM, writes `.pcm` files to `data/tts/`  
  - commit: `e46ff91`
- [x] **Phase 1.3** — Add `audio_backend_es8311_play_pcm_buffer()` function in `audio_backend_es8311.c` — writes pre-loaded PCM samples to I2S with 4ms attack/release envelope  
  - commit: `7b62ef5`
- [x] **Phase 1.4** — Add `audio_cue_type_t` enum (`AUDIO_CUE_TYPE_TONE`, `AUDIO_CUE_TYPE_SAMPLE`) and extend `audio_cue_definition_t` in `audio_cue_player.c`  
  - commit: `1e71f67`
- [x] **Phase 1.5** — Add `audio_cue_player_enqueue_sample()` function and modify `play_cue()` to dispatch on cue type  
  - commit: `1e71f67`
- [x] **Phase 1.6** — Add `tts_play <boot|success|failure>` REPL command in `cmd_audio_cues.c`  
  - commit: `180f528`
- [x] **Phase 1.7** — Generate PCM files with `scripts/generate_tts_cues.py`, flash SPIFFS image, validate `tts_play boot` audibly on hardware  
  - **Blocked:** requires physical hardware — AtomS3R-CAM + Atomic Echo Base connected to this machine
- [ ] **Phase 2.1** — Add NVS storage for ElevenLabs API key: `tts_set_key` and `tts_key_status` REPL commands in `cmd_audio_cues.c`
- [ ] **Phase 2.1** — Add NVS storage for ElevenLabs API key: `tts_set_key` and `tts_key_status` REPL commands in `cmd_audio_cues.c`
- [ ] **Phase 2.2** — Add `wifi_greeting_build()` function that constructs greeting text from Wi-Fi status and event type
- [ ] **Phase 2.3** — Modify event handler in `repl_main.c` to route `WIFI_MANAGER_EVENT_CONNECTED/FAILED` to TTS greetings instead of beep cues, with beep fallback
- [ ] **Phase 2.4** — Validate: real Wi-Fi connect/disconnect plays TTS greeting on hardware
- [ ] **Phase 3.1** — Add `esp_http_client` to `CMakeLists.txt` and `sdkconfig.defaults`
- [ ] **Phase 3.2** — Implement `tts_fetch_live()` function — POST to ElevenLabs, stream MP3, decode with `minimp3`, fallback to SPIFFS on error/timeout
- [ ] **Phase 3.3** — Add `tts_test_live <text>` REPL command for live TTS validation

## In Progress

## Done
