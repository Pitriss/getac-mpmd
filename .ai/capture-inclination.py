#!/usr/bin/env python3
import os
import select
import struct
import sys
import time

BASE = "/sys/bus/iio/devices"
SCALE = 0.000000174
SAMPLES = 4
SCAN_SIZE = 12
TIMEOUT = 5

def capture(n):
    d = f"{BASE}/iio:device{n}"
    dev = f"/dev/iio:device{n}"
    enabled = []
    active = False

    try:
        for name in ("in_incli_x_en", "in_incli_y_en", "in_incli_z_en"):
            path = f"{d}/scan_elements/{name}"
            with open(path, "w") as f:
                f.write("1")
            enabled.append(path)

        with open(f"{d}/buffer/length", "w") as f:
            f.write(str(SAMPLES))
        with open(f"{d}/buffer/enable", "w") as f:
            f.write("1")
        active = True

        fd = os.open(dev, os.O_RDONLY | os.O_NONBLOCK)
        try:
            data = bytearray()
            deadline = time.monotonic() + TIMEOUT

            while len(data) < SAMPLES * SCAN_SIZE:
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    break
                ready, _, _ = select.select([fd], [], [], remaining)
                if not ready:
                    continue
                chunk = os.read(fd, SAMPLES * SCAN_SIZE - len(data))
                if chunk:
                    data.extend(chunk)

            complete = len(data) // SCAN_SIZE
            print(f"  Received {len(data)} bytes ({complete} complete scans)", flush=True)
            if len(data) % SCAN_SIZE:
                print(f"  Discarding {len(data) % SCAN_SIZE} trailing bytes", flush=True)
            if complete == 0:
                raise TimeoutError("No complete sensor scans received")

            for i in range(complete):
                x, y, z = struct.unpack_from("<iii", data, i * SCAN_SIZE)
                print(
                    f"  sample {i+1}: raw=({x}, {y}, {z}) "
                    f"rad=({x*SCALE:.7f}, {y*SCALE:.7f}, {z*SCALE:.7f})",
                    flush=True
                )
        finally:
            os.close(fd)

    finally:
        if active:
            with open(f"{d}/buffer/enable", "w") as f:
                f.write("0")
        for path in enabled:
            with open(path, "w") as f:
                f.write("0")

def main():
    print("Getac V110G3 inclination capture", flush=True)
    print("Keep the device stationary during each capture.", flush=True)

    with open("/dev/tty", "r") as terminal:
        for posture in (
            "ORDINARY LAPTOP position",
            "LID OPEN 180-degree position",
            "FOLDED-FLAT TABLET position",
        ):
            print(f"\nSet {posture}, then press Enter...", flush=True)
            terminal.readline()
            print(f"\n=== {posture} ===", flush=True)
            for n in (6, 10):
                print(f"device{n}:", flush=True)
                capture(n)

    print("\nCapture complete.", flush=True)

if __name__ == "__main__":
    main()
