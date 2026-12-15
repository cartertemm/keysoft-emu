#!/usr/bin/env python3
"""Show the emulated Apex's 32 braille cells in a macOS terminal."""

import argparse
import socket


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=23572)
    args = parser.parse_args()
    with socket.create_connection(("127.0.0.1", args.port)) as connection:
        pending = bytearray()
        previous = None
        print("Connected to emulated Apex braille display.", flush=True)
        while True:
            chunk = connection.recv(4096)
            if not chunk:
                return
            pending.extend(chunk)
            while len(pending) >= 32:
                frame = bytes(pending[:32])
                del pending[:32]
                if frame == previous:
                    continue
                previous = frame
                cells = "".join(chr(0x2800 + dot_bits) for dot_bits in frame)
                print(cells, flush=True)


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, ConnectionError) as error:
        if error and not isinstance(error, KeyboardInterrupt):
            raise SystemExit(str(error)) from error
