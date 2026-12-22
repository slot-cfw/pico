import math
import struct
import sys
from pathlib import Path

GAIN = {"insert": 8, "eject": 8, "ds_insert": 16, "ds_eject": 16}
KNEE = 0.5
CEILING = 0.98


def boost(sample, gain):
    value = sample * gain / 32768
    size = abs(value)
    if size > KNEE:
        room = CEILING - KNEE
        size = KNEE + room * math.tanh((size - KNEE) / room)
    return int(math.copysign(size, value) * 32767)


source, target = map(Path, sys.argv[1:3])
for name, gain in GAIN.items():
    data = (source / f"{name}.pcm").read_bytes()
    samples = struct.unpack(f"<{len(data) // 2}h", data)
    louder = [boost(s, gain) for s in samples]
    (target / f"{name}.bin").write_bytes(struct.pack(f"<{len(louder)}h", *louder))
    rms = lambda xs: int(math.sqrt(sum(x * x for x in xs) / len(xs)))
    print(name, "rms", rms(samples), "->", rms(louder), "peak", max(map(abs, louder)))
