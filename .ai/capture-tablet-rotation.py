#!/usr/bin/env python3
import glob
import os
import select
import struct
import time

ROOT = "/sys/bus/iio/devices"
SAMPLE_SIZE = 16
SAMPLES = 12
DURATION = 8

if os.geteuid() != 0:
    raise SystemExit("Run with sudo: sudo python3 .ai/capture-tablet-rotation.py")

devices = []
for path in sorted(glob.glob(ROOT + "/iio:device*")):
    try:
        with open(path + "/name") as f:
            if f.read().strip() != "dev_rotation":
                continue
        number = path.rsplit("device", 1)[1]
        devices.append((number, path, "/dev/iio:device" + number))
    except OSError:
        pass

if not devices:
    raise SystemExit("No dev_rotation IIO devices found.")

orientation = input("Current screen orientation (portrait/landscape): ").strip().lower()
if orientation not in ("portrait", "landscape"):
    raise SystemExit("Expected portrait or landscape.")

fds = {}
enabled = []
samples = {n: [] for n, _, _ in devices}
pending = {n: b"" for n, _, _ in devices}

def write(path, value):
    with open(path, "w") as f:
        f.write(str(value))

try:
    for number, path, node in devices:
        for element in ("in_rot_quaternion_en",):
            attr = path + "/scan_elements/" + element
            write(attr, 1)
            enabled.append(attr)

        write(path + "/buffer/length", 64)
        fd = os.open(node, os.O_RDONLY | os.O_NONBLOCK)
        fds[number] = fd
        write(path + "/buffer/enable", 1)

    print("\nTABLET screen-rotation capture")
    print("Orientation:", orientation)
    print("Devices:", ", ".join("iio:device" + n for n, _, _ in devices))
    print("Keep the current screen orientation unchanged.")

    deadline = time.monotonic() + DURATION
    while time.monotonic() < deadline:
        active = [fds[n] for n, _, _ in devices if len(samples[n]) < SAMPLES]
        if not active:
            break

        ready, _, _ = select.select(active, [], [], 0.5)
        for fd in ready:
            number = next(n for n, candidate in fds.items() if candidate == fd)
            try:
                data = os.read(fd, 4096)
            except BlockingIOError:
                continue

            pending[number] += data
            while len(pending[number]) >= SAMPLE_SIZE and len(samples[number]) < SAMPLES:
                frame = pending[number][:SAMPLE_SIZE]
                pending[number] = pending[number][SAMPLE_SIZE:]
                quaternion = struct.unpack("<4i", frame)
                samples[number].append(quaternion)

    for number, _, _ in devices:
        print(f"\niio:device{number}: {len(samples[number])} samples")
        for quaternion in samples[number]:
            print(f"  quaternion_raw={quaternion}")
        if not samples[number]:
            print("  No samples received.")

finally:
    for number, path, node in devices:
        try:
            write(path + "/buffer/enable", 0)
        except OSError:
            pass

    for fd in fds.values():
        os.close(fd)

    for attr in enabled:
        try:
            write(attr, 0)
        except OSError:
            pass

print("\nCapture complete; buffers and scan elements disabled.")
