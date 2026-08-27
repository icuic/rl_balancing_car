#!/usr/bin/env python3
"""Decode RL balancing-car telemetry frames from a file or serial port."""

import argparse
import csv
import struct
import sys

SYNC = b"\xA5\x5A"
FRAME_SIZE = 50
FRAME_FORMAT = "<2sBBIIIffffffhhHBBH"
FIELDS = (
    "sequence", "period_cycles", "execution_cycles", "angle_deg",
    "gyro_balance", "gyro_turn", "battery_v", "velocity_left",
    "velocity_right", "motor_left", "motor_right", "dropped_frames",
    "stop_flag", "mode", "period_us", "execution_us",
)


def crc16_ccitt(data: bytes) -> int:
    crc = 0xFFFF
    for value in data:
        crc ^= value << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def frames(stream):
    buffer = bytearray()
    while True:
        chunk = stream.read(256)
        if not chunk:
            return
        buffer.extend(chunk)
        while len(buffer) >= FRAME_SIZE:
            offset = buffer.find(SYNC)
            if offset < 0:
                del buffer[:-1]
                break
            if offset:
                del buffer[:offset]
            if len(buffer) < FRAME_SIZE:
                break
            candidate = bytes(buffer[:FRAME_SIZE])
            if candidate[2] != 1 or candidate[3] != FRAME_SIZE:
                del buffer[0]
                continue
            expected = struct.unpack_from("<H", candidate, 48)[0]
            if crc16_ccitt(candidate[2:48]) != expected:
                del buffer[0]
                continue
            del buffer[:FRAME_SIZE]
            values = struct.unpack(FRAME_FORMAT, candidate)
            yield values[3:17]


def open_input(path: str, baud: int):
    if path == "-":
        return sys.stdin.buffer
    if path.startswith("/dev/"):
        try:
            import serial
        except ImportError as error:
            raise SystemExit("serial input requires pyserial") from error
        return serial.Serial(path, baudrate=baud, timeout=1)
    return open(path, "rb")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("input", help="capture file, /dev serial device, or - for stdin")
    parser.add_argument("--baud", type=int, default=115200)
    args = parser.parse_args()

    writer = csv.writer(sys.stdout)
    writer.writerow(FIELDS)
    with open_input(args.input, args.baud) as stream:
        for values in frames(stream):
            base = values[:14]
            writer.writerow(base + (base[1] / 72.0, base[2] / 72.0))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
