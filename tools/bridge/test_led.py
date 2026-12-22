#!/usr/bin/env python3
"""Blink the LED on a SIMA. Ctrl-C to quit.

Usage:
    python3 test_led.py /dev/ttyACM0 aa:bb:cc:dd:ee:02
"""

import sys
import time

from link import Link
from node import Node
from subsystems import LED


def main():
    if len(sys.argv) < 3:
        print(f"usage: {sys.argv[0]} <serial_port> <sima_mac>")
        sys.exit(1)

    port = sys.argv[1]
    mac = bytes.fromhex(sys.argv[2].replace(":", ""))

    link = Link(port)
    sima = Node(link, mac)
    led = LED(sima)

    print(f"Blinking LED on {mac.hex(':')} — Ctrl-C to quit")
    state = False
    try:
        while True:
            state = input("LED VALUE ~> ")
            seq = led.set(bool(int(state)))
            print(f"  sent LED={'on ' if state else 'off'} seq={seq}")
            time.sleep(0.5)
    except KeyboardInterrupt:
        print("\nbye")


if __name__ == "__main__":
    main()
