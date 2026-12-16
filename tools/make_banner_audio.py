#!/usr/bin/env python3
"""Generate a short original zombie groan for the 3DS HOME Menu banner."""
import math
import random
import struct
import wave

random.seed(23)
rate = 11025
duration = 0.72
with wave.open("build/banner_groan.wav", "wb") as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(rate)
    frames = bytearray()
    for i in range(int(rate * duration)):
        t = i / rate
        phase = 2 * math.pi * (116 * t - 24 * t * t / duration)
        envelope = min(1.0, t / 0.045) * min(1.0, (duration - t) / 0.16)
        rasp = random.random() * 2 - 1
        voice = 0.62 * math.sin(phase) + 0.23 * math.sin(2 * phase) + 0.38 * rasp
        voice *= envelope * (0.72 + 0.28 * math.sin(2 * math.pi * 3 * t) ** 2)
        sample = max(-32768, min(32767, int(voice * 21000)))
        frames.extend(struct.pack("<h", sample))
    wav.writeframes(frames)
