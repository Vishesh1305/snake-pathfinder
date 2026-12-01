"""Reproduce original pixel artwork and synthesized PCM audio using Python's standard library."""
from pathlib import Path
import math
import random
import struct
import wave
import zlib

ROOT = Path(__file__).resolve().parents[1] / 'Assets'


def png(path, width, height, pixels):
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    raw = b''.join(b'\0' + bytes(pixels[y * width * 4:(y + 1) * width * 4]) for y in range(height))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def artwork():
    width, height = 256, 32
    pixels = [0] * (width * height * 4)
    for tile in range(8):
        for y in range(32):
            for x in range(32):
                color = (0, 0, 0, 0)
                inside = 4 <= x < 28 and 4 <= y < 28
                if tile in (0, 1, 2, 3) and inside:
                    color = (37, 203 + y, 154 + x, 255)
                    if tile == 0 and x in range(21, 25) and (y in range(8, 12) or y in range(20, 24)):
                        color = (9, 24, 39, 255)
                    if tile == 1 and x % 8 == 0:
                        color = (23, 158, 135, 255)
                    if tile == 2 and not ((4 <= x < 22 and 10 <= y < 22) or (10 <= x < 22 and 10 <= y < 28)):
                        color = (0, 0, 0, 0)
                    if tile == 3 and abs(y - 16) > (x - 2) * .48:
                        color = (0, 0, 0, 0)
                if tile == 4:
                    if abs(x - 16) + abs(y - 18) < 13:
                        color = (255, 88 + y * 2, 113, 255)
                    if 15 <= x <= 18 and 3 <= y <= 8:
                        color = (143, 248, 170, 255)
                    if 11 <= x < 15 and 12 <= y < 16:
                        color = (255, 216, 212, 255)
                if tile == 5 and 1 <= x < 31 and 1 <= y < 31:
                    color = (41 + (x + y) % 7, 60 + (x + y) % 7, 85 + (x + y) % 7, 255)
                    if x < 3 or y < 3:
                        color = (76, 107, 131, 255)
                    if x == y and 9 <= x < 23:
                        color = (72, 96, 120, 255)
                if tile == 6:
                    color = (10 + (x + y) % 3, 18 + (x + y) % 3, 31 + (x + y) % 3, 255)
                    if x == 0 or y == 0:
                        color = (20, 34, 48, 255)
                if tile == 7 and (abs(x - 16) < 3 or abs(y - 16) < 3) and inside:
                    color = (116, 239, 218, 255)
                i = (y * width + tile * 32 + x) * 4
                pixels[i:i + 4] = color
    png(ROOT / 'Sprites/atlas.png', width, height, pixels)
    width, height = 640, 240
    pixels = []
    for y in range(height):
        for x in range(width):
            grid = x % 32 == 0 or y % 32 == 0
            glow = max(0, 1 - math.hypot((x - 420) / 320, (y - 100) / 180))
            color = (int(9 + glow * 9), int(17 + glow * 25), int(30 + glow * 28), 255)
            if grid:
                color = (22, 41, 55, 255)
            # Circuit snake, with a right-facing head and a bright goal.
            on = (80 < x < 420 and 96 < y < 116) or (80 < x < 100 and 96 < y < 180) or (80 < x < 240 and 160 < y < 180)
            if on:
                color = (48, 221, 175, 255)
            if 394 < x < 426 and 90 < y < 122:
                color = (85, 245, 197, 255)
                if 414 < x < 420 and 94 < y < 100:
                    color = (10, 24, 32, 255)
            if abs(x - 510) + abs(y - 106) < 18:
                color = (255, 114, 137, 255)
            pixels.extend(color)
    png(ROOT / 'UI/menu.png', width, height, pixels)


def wav(path, samples, rate=22050):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), 'wb') as output:
        output.setparams((1, 2, rate, 0, 'NONE', 'not compressed'))
        output.writeframes(b''.join(struct.pack('<h', max(-32767, min(32767, int(s * 32767)))) for s in samples))


def audio():
    rate = 22050
    for name, notes in [('eat', [660, 880, 1320]), ('click', [540]), ('start', [330, 440, 660]), ('stop', [440, 330]), ('lose', [330, 247, 165]), ('win', [440, 554, 660, 880])]:
        duration = .09
        samples = []
        for frequency in notes:
            for i in range(int(rate * duration)):
                t = i / rate
                envelope = math.sin(math.pi * t / duration) ** 2
                samples.append(.19 * envelope * (math.sin(math.tau * frequency * t) + .2 * math.sin(math.tau * frequency * 2 * t)))
        wav(ROOT / f'Audio/SFX/{name}.wav', samples)
    # Eight bars of mellow arpeggios and bass, exact loop boundaries with smooth note envelopes.
    for name, base in [('menu', 110), ('gameplay', 130.8128), ('simulation', 98)]:
        samples = []
        rng = random.Random(12)
        for beat in range(64):
            chord = [0, 5, 9, 7][beat // 16]
            frequency = base * 2 ** ((chord + [0, 7, 12, 16, 12, 7, 19, 7][beat % 8]) / 12)
            for i in range(rate // 4):
                t = i / rate
                env = math.sin(math.pi * t / .25) ** 2
                pad = math.sin(math.tau * frequency * t) * .065
                bass = math.sin(math.tau * base * .5 * 2 ** (chord / 12) * t) * .075
                tick = (rng.random() * 2 - 1) * math.exp(-t * 90) * .018 if beat % 2 == 0 else 0
                samples.append(env * (pad + bass) + tick)
        wav(ROOT / f'Audio/Music/{name}.wav', samples)


if __name__ == '__main__':
    artwork()
    audio()
    print('Generated original sprite atlas, menu art, three music loops and six effects.')
