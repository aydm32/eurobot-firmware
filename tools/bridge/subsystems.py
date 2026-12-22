"""Subsystem classes — LED, Motor, IMU, EStop, ...

Each class knows its subsystem ID and its command IDs. It does NOT know
about COBS, CRCs, USB, or MAC addresses — it only calls into a Node.

IDs must match protocol.h.
"""

import struct

from node import Node

# ---- Subsystem IDs (must match subsys_t in protocol.h) ----------------
SUBSYS_LED = 1
SUBSYS_MOTOR = 2
SUBSYS_IMU = 3
SUBSYS_ESTOP = 4
SUBSYS_NODE = 5

# ---- Per-subsystem command IDs (must match the enums in protocol.h) ---
LED_CMD_SET = 1

MOTOR_CMD_SET = 1
MOTOR_CMD_STOP = 2
MOTOR_CMD_ESTOP = 3

MOTOR_LEFT = 0
MOTOR_RIGHT = 1


# ======================================================================
class LED:
    def __init__(self, node: Node):
        self.node = node

    def set(self, on: bool) -> int:
        args = struct.pack("<B", 1 if on else 0)
        return self.node.send_cmd(SUBSYS_LED, LED_CMD_SET, args)


# ======================================================================
class Motor:
    def __init__(self, node: Node):
        self.node = node

    def set(self, side: int, duty: float) -> int:
        """duty in [-1.0, 1.0], sent as int16 in milli-units."""
        milli = max(-1000, min(1000, int(round(duty * 1000))))
        args = struct.pack("<Bh", side, milli)
        return self.node.send_cmd(SUBSYS_MOTOR, MOTOR_CMD_SET, args)

    def stop(self) -> int:
        return self.node.send_cmd(SUBSYS_MOTOR, MOTOR_CMD_STOP)

    def estop(self) -> int:
        return self.node.send_cmd(SUBSYS_MOTOR, MOTOR_CMD_ESTOP)
