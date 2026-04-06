---
title: ElevenLabs Platform Overview
doc_type: reference
topics: tts, cloud-api
intent: long-term
status: active
created: 2026-04-05
source_url: https://elevenlabs.io/docs/overview/capabilities/text-to-speech
---

# ElevenLabs Platform Overview

Source: <https://elevenlabs.io/docs/overview/capabilities/text-to-speech>
Retrieved: 2026-04-05

## What ElevenLabs Does

ElevenLabs Text-to-Speech (TTS) API turns text into lifelike audio with nuanced intonation, pacing and emotional awareness. The models adapt to textual cues across 32+ languages and multiple voice styles.

## Key Facts

- **Determinism:** Output is nondeterministic — use the `seed` parameter for more consistent results
- **Free regenerations:** Up to 2 free regenerations per generation (same content and parameters only)
- **Ownership:** You retain ownership of generated audio; commercial use requires a paid plan
- **Low-latency:** Flash models (`eleven_flash_v2_5`) achieve ~75 ms latency
- **Large text:** Split long text into segments; use `previous_text` / `next_text` to maintain prosody

## Model Selection Guide

### eleven_flash_v2_5 — Recommended for firmware

- Ultra-low latency (~75 ms)
- 32 languages
- 40,000 character limit
- Best for real-time / on-demand generation
- 50% lower price per character than Multilingual v2

### eleven_multilingual_v2 — Premium quality

- Highest quality audio
- 29 languages
- 10,000 character limit
- Most stable on long-form generation
- ~1–2 s latency

### eleven_v3 — Emotional / expressive

- Multi-speaker dialogue support
- Audio tags like `[laughs]`, `[whispers]`
- 70+ languages
- 5,000 character limit
- Best for storytelling and character voices

## Voice Options

- **Voice library:** 3,000+ community-shared voices
- **Instant Voice Cloning:** Quick voice replication from a short sample
- **Professional Voice Cloning:** Highest-fidelity replica
- **Voice Design:** Generate custom voices from text descriptions

Default voice: Rachel (`21m00Tcm4TlvDq8ikWAM`) — American female

## Voice Settings

| Setting | Range | Effect |
|---------|-------|--------|
| Stability | 0.0–1.0 | Low = expressive, High = consistent |
| Similarity Boost | 0.0–1.0 | Higher = closer to original voice |
| Style Exaggeration | 0.0–1.0 | Amplifies natural voice style |

Recommended starting point: stability 0.5, similarity_boost 0.75

## PCM Output Format Details

ElevenLabs supports raw PCM output at 16 kHz, 22.05 kHz, 24 kHz, and 44.1 kHz sample rates. Format: signed 16-bit little-endian, mono.

The `pcm_16000` format is the best match for the existing firmware's 16 kHz I2S pipeline. No MP3 decoder needed.

## Prompting Tips

The model interprets emotional context directly from text:
- Exclamation marks increase excitement
- Descriptive text like "she said excitedly" influences emotion
- But descriptive text will also be spoken — must be trimmed from output if not wanted
- For firmware greetings, use simple declarative sentences with natural punctuation

## Authentication

- API key passed via `xi-api-key` header
- Get key from: elevenlabs.io → Developer → API Key
- Free tier: 10,000 characters/month
- Starter tier ($5/mo): 30,000 characters/month
- Creator tier ($22/mo): 100,000 characters/month
