---
title: ElevenLabs API Reference
doc_type: reference
topics: tts, cloud-api
intent: long-term
status: active
created: 2026-04-05
source_url: https://elevenlabs.io/docs/api-reference/text-to-speech/convert
---

# ElevenLabs API Reference

Source: official ElevenLabs docs at <https://elevenlabs.io/docs/api-reference/text-to-speech/convert>
Retrieved: 2026-04-05

## Text-to-Speech Endpoint

**POST** `https://api.elevenlabs.io/v1/text-to-speech/{voice_id}`

Converts text into speech using a voice of your choice and returns audio.

### Path Parameters

| Parameter | Type | Required | Description |
|-----------|------|----------|-------------|
| `voice_id` | string | Yes | ID of the voice to be used. Use the List Voices endpoint to get available voices. |

### Headers

| Header | Type | Required | Description |
|--------|------|----------|-------------|
| `xi-api-key` | string | Yes | Your ElevenLabs API key |
| `Content-Type` | string | Yes | `application/json` |

### Query Parameters

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `enable_logging` | boolean | `true` | Set to `false` for zero retention mode (enterprise only) |
| `optimize_streaming_latency` | integer | null | Deprecated. 0=none, 1=normal, 2=strong, 3=max, 4=max+text_normalizer_off |
| `output_format` | enum | `mp3_44100_128` | Output format: `codec_sample_rate_bitrate`. See format table below. |

### Request Body (JSON)

| Field | Type | Required | Default | Description |
|-------|------|----------|---------|-------------|
| `text` | string | Yes | — | The text that will get converted into speech |
| `model_id` | string | No | `eleven_multilingual_v2` | Model identifier. See model table. |
| `language_code` | string or null | No | null | ISO 639-1 language code to enforce |
| `voice_settings` | object or null | No | null | Override stored voice settings for this request |
| `seed` | integer or null | No | null | Deterministic sampling seed (0–4294967295) |
| `previous_text` | string or null | No | null | Text before current request (improves continuity) |
| `next_text` | string or null | No | null | Text after current request (improves continuity) |
| `apply_text_normalization` | enum | `auto` | `auto`, `on`, or `off` |

### voice_settings Object

| Field | Type | Range | Description |
|-------|------|-------|-------------|
| `stability` | float | 0.0–1.0 | Low = varied/expressive, High = consistent/predictable |
| `similarity_boost` | float | 0.0–1.0 | Higher = closer to original voice. Sweet spot: 0.75 |
| `style_exaggeration` | float | 0.0–1.0 | Amplifies voice's natural style. Start at 0.0 |

### Response

Binary audio file in the requested output format.

## Output Formats (for TTS)

| Format String | Description | Tier Requirement |
|---------------|-------------|-----------------|
| `mp3_44100_128` | MP3, 44.1 kHz, 128 kbps (default) | All tiers |
| `mp3_44100_192` | MP3, 44.1 kHz, 192 kbps | Creator+ |
| `pcm_16000` | PCM signed 16-bit LE, 16 kHz, mono | All tiers |
| `pcm_22050` | PCM signed 16-bit LE, 22.05 kHz, mono | All tiers |
| `pcm_24000` | PCM signed 16-bit LE, 24 kHz, mono | All tiers |
| `pcm_44100` | PCM signed 16-bit LE, 44.1 kHz, mono | Pro+ |
| `ulaw_8000` | μ-law, 8 kHz (Twilio-compatible) | All tiers |

**Key insight for ESP32:** The `pcm_16000` format is perfect because the existing audio backend already uses 16 kHz sample rate with 32-bit stereo I2S framing. PCM output eliminates the need for an MP3 decoder on the microcontroller.

## Models

| Model ID | Best For | Latency | Languages | Char Limit |
|----------|----------|---------|-----------|------------|
| `eleven_flash_v2_5` | Real-time, chatbots, live agents | ~75 ms | 32 | 40,000 |
| `eleven_multilingual_v2` | Premium quality, audiobooks | ~1–2 s | 29 | 10,000 |
| `eleven_v3` | Emotional, multi-speaker, drama | ~1–2 s | 70+ | 5,000 |

**Recommendation for firmware:** Use `eleven_flash_v2_5` for lowest latency when generating spoken greetings on demand.

## List Voices Endpoint

**GET** `https://api.elevenlabs.io/v1/voices`

### Headers

| Header | Type | Required |
|--------|------|----------|
| `xi-api-key` | string | Yes |

### Query Parameters

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `page_size` | integer | 10 | Max voices per page (max 100) |
| `search` | string | null | Filter by name, description, labels |
| `voice_type` | string | null | `personal`, `community`, `default`, `workspace` |

### Response

```json
{
  "voices": [
    {
      "voice_id": "21m00Tcm4TlvDq8ikWAM",
      "name": "Rachel",
      "category": "premade",
      "labels": { "accent": "american", "gender": "female" }
    }
  ],
  "has_more": false,
  "total_count": 1
}
```

## Quick cURL Example

```bash
curl -X POST https://api.elevenlabs.io/v1/text-to-speech/21m00Tcm4TlvDq8ikWAM \
  -H "xi-api-key: YOUR_API_KEY" \
  -H "Content-Type: application/json" \
  -d '{
    "text": "Welcome to ElevenLabs. This is your first generated voice.",
    "model_id": "eleven_flash_v2_5",
    "voice_settings": {
      "stability": 0.5,
      "similarity_boost": 0.75
    }
  }' \
  --output speech.mp3
```

Voice ID `21m00Tcm4TlvDq8ikWAM` is Rachel (default female voice).
