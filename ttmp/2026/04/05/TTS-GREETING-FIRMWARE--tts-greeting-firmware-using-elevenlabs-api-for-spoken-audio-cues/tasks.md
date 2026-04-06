# Tasks

## TODO

- [ ] Add tasks here

- [ ] Phase 0: Copy existing project, verify build, get ElevenLabs API key, test API from laptop
- [ ] Phase 1: Add audio_backend_es8311_play_pcm() for 16-bit mono to 32-bit stereo conversion, test with pcm_test command
- [ ] Phase 2: Implement tts_client with esp_http_client HTTPS POST to ElevenLabs, add tts_say REPL command, test on hardware
- [ ] Phase 3: Implement tts_player with NVS caching, playback task, tts_cache_all and tts_boot REPL commands
- [ ] Phase 4: Wire TTS greetings to Wi-Fi events in repl_main.c callback, add live/cached mode toggle
- [ ] Phase 5: Pre-generate greetings with Python script, add flash tooling, polish error handling and fallback logic
