# Changelog

## 2026-04-05

- Initial workspace created


## 2026-04-05

Investigation: read wifi_audio_cues_lab source, research ElevenLabs TTS API, design phased architecture (Phase 1 SPIFFS+cached, Phase 2 event integration, Phase 3 live TTS), write implementation plan with API signatures only, create docmgr ticket and diary, upload to reMarkable

### Related Files

- /home/manuel/code/others/kball/esp-projects/ttmp/2026/04/05/WIFI-AUDIO-CUES-TTS-GREETING--tts-greeting-version-of-audio-cue-firmware-using-elevenlabs-api/design/01-tts-greeting-analysis-and-implementation-plan.md — analysis and plan
- /home/manuel/code/others/kball/esp-projects/ttmp/2026/04/05/WIFI-AUDIO-CUES-TTS-GREETING--tts-greeting-version-of-audio-cue-firmware-using-elevenlabs-api/reference/01-investigation-diary.md — investigation diary
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab — repo analyzed


## 2026-04-05

Phase 1.1 done: SPIFFS partition table, mount at /spiffs in app_main, build passes. Fix: use esp_spiffs.h not esp_vfs_spiffs.h, add esp_timer to REQUIRES (commit 07a9550)

### Related Files

- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/CMakeLists.txt — added esp_timer REQUIRES
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/repl_main.c — SPIFFS init and mount
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/partitions.csv — SPIFFS partition definition
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/sdkconfig.defaults — SPIFFS menuconfig flags


## 2026-04-05

Phases 1.1–1.6 done: SPIFFS partition+mnt (07a9550), generation script (e46ff91), PCM backend (7b62ef5), cue player extension (1e71f67), tts_play command (180f528). Build passes. Diary updated. Fix: esp_spiffs.h not esp_vfs_spiffs.h, add esp_timer REQUIRES, correct Python venv idf5.1_py3.11_env

### Related Files

- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/CMakeLists.txt — added esp_timer REQUIRES
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_backend_es8311.c — PCM playback
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/audio_cue_player.c — SAMPLE cue type
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/cmd_audio_cues.c — tts_play command
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/repl_main.c — SPIFFS init
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/partitions.csv — SPIFFS partition
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/scripts/generate_tts_cues.py — ElevenLabs generation script
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/sdkconfig.defaults — SPIFFS menuconfig


## 2026-04-05

Phases 2.2+2.3 done: Wi-Fi event routing with TTS + beep fallback (c7c0f5b). Fixed bss overflow by reducing PCM buffers to 1s (32KB each). Diary step 8, tasks 2.2+2.3 checked. Partition table warning noted — needs hardware verification.

### Related Files

- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/cmd_audio_cues.c — reduced buffer 4s → 1s to fit SRAM
- /home/manuel/code/others/kball/esp-projects/wifi_audio_cues_lab/main/repl_main.c — Wi-Fi event → TTS routing

