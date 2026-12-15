#!/usr/bin/env python3
"""Send braille keyboard chords to the emulated Apex from macOS Terminal."""

import argparse
import socket
import time

DOT_CODES = (25, 26, 27, 22, 21, 20, 28, 19)
SPECIAL = {"space": 125, "backspace": 28, "enter": 19}


def chord_codes(chord):
    parts = chord.lower().split("+")
    codes = []
    for part in parts:
        if part in SPECIAL:
            codes.append(SPECIAL[part])
        elif part and all(c in "12345678" for c in part):
            codes.extend(DOT_CODES[int(c) - 1] for c in part)
        else:
            raise ValueError(f"Unknown chord {chord!r}; try 1, 145, space, or space+123456")
    if len(codes) != len(set(codes)):
        raise ValueError(f"Repeated key in {chord!r}")
    return codes


def send_chord(connection, chord):
    if chord == "power-off":
        connection.sendall(bytes((3, 1)))
        return
    codes = chord_codes(chord)
    for code in codes:
        connection.sendall(bytes((1, code)))
    time.sleep(0.04)
    for code in reversed(codes):
        connection.sendall(bytes((1, code | 0x80)))
    time.sleep(0.06)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("chords", nargs="*", help="chords such as 145, space, enter, space+123456")
    parser.add_argument("--port", type=int, default=23571)
    args = parser.parse_args()
    with socket.create_connection(("127.0.0.1", args.port)) as connection:
        if args.chords:
            for chord in args.chords:
                send_chord(connection, chord)
        else:
            print("Enter one braille chord per line, or 'quit'.", flush=True)
            while True:
                try:
                    chord = input("braille> ").strip()
                except EOFError:
                    break
                if chord == "quit":
                    break
                try:
                    send_chord(connection, chord)
                except ValueError as error:
                    print(error, flush=True)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except (ConnectionError, OSError, ValueError) as error:
        raise SystemExit(str(error)) from error
