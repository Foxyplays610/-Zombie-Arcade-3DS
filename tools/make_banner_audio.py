#!/usr/bin/env python3
"""Generate a short stereo PCM zombie groan for the Nintendo 3DS HOME Menu banner."""
import math
import random
import struct
import wave

random.seed(23)
rate = 22050
duration = 1.25
with wave.open("build/banner_groan.wav", "wb") as wav:
    wav.setnchannels(2)
    wav.setsampwidth(2)
    wav.setframerate(rate)
    frames = bytearray()
    for i in range(int(rate * duration)):
        t = i / rate
        phase = 2 * math.pi * (108 * t - 25 * t * t / duration)
        envelope = min(1.0, t / 0.055) * min(1.0, (duration - t) / 0.24)
        rasp = random.random() * 2 - 1
        voice = (0.58 * math.sin(phase) + 0.24 * math.sin(2 * phase) + 0.32 * rasp)
        voice *= envelope * (0.78 + 0.22 * math.sin(2 * math.pi * 2.2 * t) ** 2)
        left = max(-32768, min(32767, int(voice * 22500)))
        right_voice = voice * 0.88 + 0.12 * math.sin(phase * 0.97)
        right = max(-32768, min(32767, int(right_voice * 22500)))
        frames.extend(struct.pack("<hh", left, right))
    wav.writeframes(frames)
