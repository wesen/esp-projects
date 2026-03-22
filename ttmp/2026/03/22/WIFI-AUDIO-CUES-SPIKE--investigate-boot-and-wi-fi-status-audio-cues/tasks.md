# Tasks

## TODO

- [x] Confirm the current board's audio output path: Atom EchoS3R base with ES8311 codec, NS4150B amplifier, and onboard speaker
- [x] Decide that "major chord" and "minor chord" do not need to be true simultaneous triads; use arpeggiated cues
- [x] Choose the new project name and backend strategy, using `wifi_audio_cues_lab` with a vendored ES8311/I2S backend
- [ ] Reuse `wifi_repl_lab` as the software base for REPL, NVS, and Wi-Fi lifecycle
- [ ] Add an `audio_cue_player` abstraction with queued cue playback
- [ ] Implement an ES8311/I2S/amp-backed playback backend for the Atom EchoS3R pin map
- [ ] Wire boot, Wi-Fi success, and Wi-Fi failure events to cue requests
- [x] Keep the conservative small image header convention for this lab project
- [x] Expose manual REPL cue commands for bring-up and testing
- [x] Queue cue requests instead of interrupting in-flight playback
- [x] Target roughly `500 ms` total per cue and keep timing data-driven for easy retuning
- [x] Deduplicate identical pending cue requests at enqueue time
- [x] Apply deduplication only to pending queue entries, not the currently playing cue
- [x] Use separate data-driven note/timing tables per cue
- [ ] Validate that playback does not block or destabilize the REPL
- [ ] Validate that queued cues both play when triggered back-to-back
- [ ] Validate that repeated identical cue requests are deduplicated while the current cue continues playing
- [ ] Write a project playbook with hardware wiring and verification steps
