#!/usr/bin/env python3
"""Build a clean HOME Menu banner groan from the bundled CC0 zombie recording."""
import pathlib
import struct
import wave

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets" / "audio" / "zombie_16.wav"
OUTPUT = ROOT / "build" / "banner_groan.wav"
RATE = 22050
GAIN = 0.48
MAX_SAMPLES = int(RATE * 1.35)

def read_pcm(path):
    with wave.open(str(path), "rb") as src:
        channels, width, rate = src.getnchannels(), src.getsampwidth(), src.getframerate()
        frames = src.readframes(src.getnframes())
    if width not in (1, 2, 3, 4):
        raise ValueError("Unsupported banner source PCM width")
    values = []
    step = width * channels
    for offset in range(0, len(frames) - step + 1, step):
        total = 0
        for ch in range(channels):
            raw = frames[offset + ch * width:offset + (ch + 1) * width]
            if width == 1:
                sample = (raw[0] - 128) << 8
            else:
                sample = int.from_bytes(raw, "little", signed=True)
                sample >>= (width - 2) * 8
            total += sample
        values.append(int(total / channels))
    if rate != RATE and values:
        out_count = int(len(values) * RATE / rate)
        resampled = []
        for i in range(out_count):
            pos = i * rate / RATE
            lo = int(pos)
            hi = min(lo + 1, len(values) - 1)
            frac = pos - lo
            resampled.append(int(values[lo] * (1.0 - frac) + values[hi] * frac))
        values = resampled
    return values[:MAX_SAMPLES]

def main():
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    samples = read_pcm(SOURCE)
    if not samples:
        raise RuntimeError("The CC0 zombie recording is empty")
    # Short fade-in/out and conservative gain prevent clicks and harsh peaks.
    count = len(samples)
    stereo = bytearray()
    for i, sample in enumerate(samples):
        fade_in = min(1.0, i / max(1.0, RATE * 0.025))
        fade_out = min(1.0, (count - 1 - i) / max(1.0, RATE * 0.22))
        value = max(-32768, min(32767, int(sample * GAIN * fade_in * fade_out)))
        stereo.extend(struct.pack("<hh", value, value))
    with wave.open(str(OUTPUT), "wb") as out:
        out.setnchannels(2)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(stereo)
    print("Created clean recorded HOME Menu zombie groan:", OUTPUT)

if __name__ == "__main__":
    main()
