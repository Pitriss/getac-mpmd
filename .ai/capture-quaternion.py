#!/usr/bin/env python3
import glob
import os
import select
import struct
import time

ROOT = "/sys/bus/iio/devices"
SAMPLE_SIZE = 16
SAMPLES = 12

devices = []
for path in sorted(glob.glob(ROOT + "/iio:device*")):
    try:
        with open(path + "/name") as f:
            name = f.read().strip()
        if name == "dev_rotation":
            number = path.rsplit("device", 1)[1]
            devices.append((number, path, "/dev/iio:device" + number))
    except OSError:
        pass

if not devices:
    raise SystemExit("No dev_rotation IIO devices found.")

enabled = []
fds = {}

def write(path, value):
    with open(path, "w") as f:
        f.write(str(value))

try:
    for number, path, node in devices:
        write(path + "/scan_elements/in_rot_quaternion_en", 1)
        enabled.append(path)
        write(path + "/buffer/length", 64)
        fd = os.open(node, os.O_RDONLY | os.O_NONBLOCK)
        fds[number] = fd
        write(path + "/buffer/enable", 1)

    print("Quaternion capture")
    print("Devices:", ", ".join("iio:device" + n for n, _, _ in devices))
    print("Keep each position stationary during capture.")

    positions = (
        "ORDINARY LAPTOP",
        "LAPTOP OPEN 180 DEGREES",
        "FOLDED-FLAT TABLET",
        "FOLDED-FLAT TABLET, WHOLE DEVICE TURNED 90 DEGREES",
    )

    for label in positions:
        input(f"\nSet {label} position, then press Enter...")
        print("Waiting 5 seconds for stabilization...")
        time.sleep(5)

        for number, path, node in devices:
            samples = []
            pending = b""
            deadline = time.monotonic() + 5

            while len(samples) < SAMPLES and time.monotonic() < deadline:
                ready, _, _ = select.select([fds[number]], [], [], 0.5)
                if not ready:
                    continue
                try:
                    data = os.read(fds[number], 4096)
                except BlockingIOError:
                    continue
                if not data:
                    continue
                pending += data
                while len(pending) >= SAMPLE_SIZE and len(samples) < SAMPLES:
                    raw = struct.unpack("<4i", pending[:SAMPLE_SIZE])
                    pending = pending[SAMPLE_SIZE:]
                    samples.append(raw)

            print(f"\niio:device{number}: {len(samples)} samples")
            for raw in samples:
                scaled = tuple(round(v * 0.0001, 7) for v in raw)
                print(f"  raw={raw} scaled={scaled}")

            if not samples:
                print("  No samples received.")

finally:
    for number, path, node in devices:
        try:
            write(path + "/buffer/enable", 0)
        except OSError:
            pass
    for fd in fds.values():
        try:
            os.close(fd)
        except OSError:
            pass
    for path in enabled:
        try:
            write(path + "/scan_elements/in_rot_quaternion_en", 0)
        except OSError:
            pass

print("\nCapture complete; buffers disabled.")
