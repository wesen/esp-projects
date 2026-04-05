#!/usr/bin/env python3
"""
scripts/generate_tts_cues.py

Generate TTS audio files for wifi_audio_cues_lab using the ElevenLabs API.
Each cue is synthesized as MP3, decoded to raw 16kHz mono 16-bit signed PCM,
and written to data/tts/<cue>.pcm.

Usage:
    python scripts/generate_tts_cues.py [--api-key <key>] [--voice-id <id>] [--dry-run]

Environment:
    ELEVENLABS_API_KEY  — API key from ElevenLabs dashboard
    ELEVENLABS_VOICE_ID — voice_id to use (optional, defaults to a warm English voice)

The data/tts/ directory is created relative to the project root (the directory
containing this script's parent).

Output format: raw PCM, 16 000 Hz, mono, signed 16-bit integer, little-endian.
This format matches the audio_backend_es8311.c playback path (16kHz sample rate,
stereo interleaved — the caller upmixes mono to stereo by duplicating samples).
"""

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

import requests

# ---------------------------------------------------------------------------
# Greeting text definitions
# ---------------------------------------------------------------------------
# Each entry: (cue_id, filename_base, greeting_text)
CUES = [
    ("boot",     "boot",     "boot complete"),
    ("success",  "connected", "connected"),
    ("failure",  "failed",   "connection failed"),
]

# ---------------------------------------------------------------------------
# Default voice — a warm, clear English voice appropriate for short greetings
# ---------------------------------------------------------------------------
DEFAULT_VOICE_ID = "TxGEqnHWzWw8sINqL3aK"  # Bella — warm female voice

# ---------------------------------------------------------------------------
# Output directory relative to this script's parent
# ---------------------------------------------------------------------------
SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent
OUTPUT_DIR = PROJECT_ROOT / "data" / "tts"


def get_api_key(key_arg: str | None) -> str:
    """Return the API key from arg or ELEVENLABS_API_KEY env var."""
    if key_arg:
        return key_arg
    env_key = os.environ.get("ELEVENLABS_API_KEY", "")
    if env_key:
        return env_key
    raise RuntimeError(
        "No ElevenLabs API key found. Pass --api-key or set ELEVENLABS_API_KEY"
    )


def get_voice_id(id_arg: str | None) -> str:
    """Return the voice ID from arg, ELEVENLABS_VOICE_ID env var, or default."""
    return (
        id_arg
        or os.environ.get("ELEVENLABS_VOICE_ID", "")
        or DEFAULT_VOICE_ID
    )


def synthesize_to_mp3(api_key: str, voice_id: str, text: str) -> bytes:
    """
    POST to ElevenLabs TTS API and return raw MP3 bytes.

    Raises requests.HTTPError on non-2xx response.
    """
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{voice_id}"
    headers = {
        "xi-api-key": api_key,
        "Content-Type": "application/json",
        "Accept": "audio/mpeg",
    }
    payload = {
        "text": text,
        "model_id": "eleven_monolingual_v1",
        "voice_settings": {
            "stability": 0.5,
            "similarity_boost": 0.75,
            "style": 0.0,
            "use_speaker_boost": True,
        },
    }

    print(f"  Requesting TTS: \"{text}\" (voice={voice_id})")
    response = requests.post(url, headers=headers, json=payload, timeout=30)
    response.raise_for_status()
    return response.content


def convert_mp3_to_pcm(mp3_data: bytes) -> bytes:
    """
    Decode MP3 to raw PCM using ffmpeg, resampled to 16 000 Hz mono
    signed 16-bit little-endian. Returns raw PCM bytes.
    """
    # Write MP3 to a temp file so ffmpeg can read it
    import tempfile
    with tempfile.NamedTemporaryFile(suffix=".mp3", delete=False) as mp3_file:
        mp3_file.write(mp3_data)
        mp3_path = mp3_file.name

    try:
        # ffmpeg decodes and resamples in one shot:
        # -i <input>        input format (mp3)
        # -ar 16000         audio sample rate 16kHz
        # -ac 1             mono
        # -f s16le          signed 16-bit little-endian PCM
        # -                  write to stdout
        result = subprocess.run(
            [
                "ffmpeg",
                "-y",           # overwrite output without asking
                "-hide_banner",
                "-loglevel", "warning",
                "-i", mp3_path,
                "-ar", "16000",
                "-ac", "1",
                "-f", "s16le",
                "-",
            ],
            capture_output=True,
            check=True,
        )
        return result.stdout
    finally:
        os.unlink(mp3_path)


def write_pcm(output_path: Path, pcm_data: bytes) -> int:
    """Write raw PCM bytes to a file. Returns byte count written."""
    output_path.parent.mkdir(parents=True, exist_ok=True)
    with open(output_path, "wb") as f:
        f.write(pcm_data)
    return len(pcm_data)


def generate_cue(api_key: str, voice_id: str, cue_id: str, filename: str, text: str) -> Path:
    """Synthesize one cue, convert to PCM, and write the output file. Returns output path."""
    mp3 = synthesize_to_mp3(api_key, voice_id, text)
    mp3_size_kb = len(mp3) / 1024
    print(f"  MP3 received: {mp3_size_kb:.1f} KB")

    pcm = convert_mp3_to_pcm(mp3)
    pcm_samples = len(pcm) // 2  # 2 bytes per 16-bit sample
    pcm_duration_s = pcm_samples / 16000
    pcm_size_kb = len(pcm) / 1024
    print(f"  PCM generated: {pcm_size_kb:.1f} KB, {pcm_samples} samples, {pcm_duration_s:.2f}s")

    output_path = OUTPUT_DIR / f"{filename}.pcm"
    written = write_pcm(output_path, pcm)
    print(f"  Wrote {written} bytes → {output_path}")
    return output_path


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate TTS PCM cue files via ElevenLabs")
    parser.add_argument(
        "--api-key",
        metavar="KEY",
        help="ElevenLabs API key (or set ELEVENLABS_API_KEY env var)",
    )
    parser.add_argument(
        "--voice-id",
        metavar="ID",
        help="ElevenLabs voice_id (or set ELEVENLABS_VOICE_ID env var)",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Print what would be generated without calling the API",
    )
    args = parser.parse_args()

    if args.dry_run:
        print(f"Output directory: {OUTPUT_DIR}")
        print(f"Voice ID: {get_voice_id(args.voice_id)}")
        print("\nDry run — would generate:")
        for cue_id, filename, text in CUES:
            print(f"  {cue_id:8s}  {filename:12s}  \"{text}\"")
        return 0

    api_key = get_api_key(args.api_key)
    voice_id = get_voice_id(args.voice_id)

    print(f"Output directory: {OUTPUT_DIR}")
    print(f"Voice ID: {voice_id}")

    print(f"\nGenerating {len(CUES)} TTS cue(s)...\n")
    for cue_id, filename, text in CUES:
        print(f"[{cue_id}] \"{text}\"")
        try:
            path = generate_cue(api_key, voice_id, cue_id, filename, text)
        except Exception as exc:
            print(f"  ERROR: {exc}")
            return 1
        print()

    # Summary
    total_bytes = sum((OUTPUT_DIR / f"{fn}.pcm").stat().st_size for _, fn, _ in CUES)
    print(f"Done. {len(CUES)} cue(s), {total_bytes / 1024:.1f} KB total.")
    return 0


if __name__ == "__main__":
    sys.exit(main())