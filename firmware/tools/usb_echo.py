#!/usr/bin/env python3
"""HAL-08: test build/usb_echo, with the console on UART and no source edits.

cmake --preset usb_echo && cmake --build --preset usb_echo
After the final authorized physical setup/flash: tools/usb_echo.py PORT
Install pyserial in your environment. Reset the diagnostic after a disconnect
or failed run; it never reconnects or replays unknown partial writes.
"""
import argparse
import math
import os
import time


def echo(port, data, timeout=5.0):
    """Stop-and-wait256 bytes; whole-run deadline and exact partial ownership."""
    if not math.isfinite(timeout) or timeout <= 0:
        raise ValueError("timeout must be positive and finite")
    deadline = time.monotonic() + timeout
    received = bytearray()
    for offset in range(0, len(data), 256):
        chunk = data[offset : offset + 256]
        sent = 0
        while sent < len(chunk):
            if time.monotonic() >= deadline:
                raise TimeoutError("USB write deadline")
            accepted = port.write(chunk[sent:])
            if not isinstance(accepted, int) or not 0 <= accepted <= len(chunk) - sent:
                raise OSError("invalid USB write count")
            sent += accepted
            if not accepted:
                time.sleep(0.001)
        reply = bytearray()
        while len(reply) < len(chunk):
            if time.monotonic() >= deadline:
                raise TimeoutError("USB read deadline")
            part = port.read(len(chunk) - len(reply))
            if len(part) > len(chunk) - len(reply):
                raise OSError("invalid USB read count")
            reply += part
        if reply != chunk:
            raise ValueError(f"USB mismatch at block {offset}")
        received += reply
    return bytes(received)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--timeout", type=float, default=5.0)
    args = parser.parse_args()
    if not math.isfinite(args.timeout) or args.timeout <= 0:
        parser.error("--timeout must be positive and finite")
    import serial

    data = os.urandom(10 * 1024)
    try:
        with serial.Serial(args.port, 115200, timeout=0.1, write_timeout=0.1) as port:
            port.reset_input_buffer()
            received = echo(port, data, args.timeout)
    except (OSError, ValueError, TimeoutError, serial.SerialException) as exc:
        print(f"USB FAIL: {exc}; reset diagnostic before retry")
        return 1
    print(f"sent {len(data)} received {len(received)} OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
