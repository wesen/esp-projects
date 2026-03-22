# Changelog

## 2026-03-22

- Initial workspace created
- Added design analysis covering Wi-Fi event integration, audio output options, and the microphone-versus-speaker hardware constraint
- Confirmed the target hardware is the M5Stack AtomS3R-CAM AI Chatbot kit with Atom EchoS3R audio base: ES8311 codec, NS4150B amplifier, MEMS microphone, and onboard speaker
- Resolved the main design questions: use arpeggiated major/minor cues rather than true simultaneous chords, keep the small image header convention, queue overlapping cue requests, and expose manual cue commands in the REPL
- Set the first cue timing target to roughly `500 ms` per cue, kept timing data-driven for easy future tuning, and chose enqueue-time deduplication for identical pending cues
- Locked in two more behavior details: deduplicate only against pending queue entries, and use separate data-driven note/timing tables per cue
- Step 1: scaffolded `wifi_audio_cues_lab` as a new sibling project and committed the baseline as `da06e52`
- Step 2: added the queued cue player, vendored ES8311/I2S playback backend, manual REPL cue commands, and Wi-Fi success/failure cue hooks in `e5d0132`
- Updated the project playbook with the Atom EchoS3R pin map, manual cue commands, build steps, and the remaining on-device validation checklist
- Step 3: corrected the audio backend to use the `AtomS3R-CAM + Atomic Echo Base` pin map and I/O-expander unmute path after boot logs showed the original standalone EchoS3R assumptions were wrong
- Step 4: added `audio_diag` and direct `tone` commands to separate backend bring-up from cue-player debugging in `c8dc56b`
- Step 5: boosted playback gain enough to make `cue_boot` audibly confirm the cue path in `c461e49`
- Step 6: reduced both codec volume and synthesized tone amplitude to a midpoint after hardware feedback showed the previous gain was too loud in `478e668`
- Step 7: retuned the cue shapes so boot is a single sustained tone, success stays ascending, and failure becomes two beeps plus a descending tail in `d47b269`
- Step 8: distilled the working audio bring-up and cue-tuning lessons into a reusable future-work playbook for this hardware family
