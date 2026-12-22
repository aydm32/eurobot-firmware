"""Node — one addressable SIMA on the ESP-NOW network.

Wraps the existing Link class. Owns:
  - the destination MAC
  - the source ID (PC = 0)
  - the sequence counter

Knows how to send an inner protocol frame via Link.send(). Knows nothing
about subsystem semantics — that lives in subsystems.py.
"""

import struct

from link import Link, MSG_CMD, MSG_PING, MSG_PONG, MSG_ACK, MSG_TELEMETRY, TEAM

PC_ID = 0


class Node:
    def __init__(self, link: Link, mac: bytes, src: int = PC_ID):
        assert len(mac) == 6, "MAC must be 6 bytes"
        self.link = link
        self.mac = mac
        self.src = src
        self._seq = 0

    def _next_seq(self) -> int:
        self._seq = (self._seq + 1) & 0xFFFF
        return self._seq

    def send(self, mtype: int, payload: bytes = b"") -> int:
        """Build an inner protocol frame and send via Link. Returns seq."""
        seq = self._next_seq()
        self.link.send(self.mac, mtype, self.src, seq, payload)
        return seq

    def send_cmd(self, subsys: int, cmd: int, args: bytes = b"") -> int:
        """Build a MSG_CMD payload [subsys][cmd][args...] and send."""
        payload = struct.pack("<BB", subsys, cmd) + args
        return self.send(MSG_CMD, payload)
