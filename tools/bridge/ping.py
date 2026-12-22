#!/usr/bin/env python3
import struct, sys, time
from link import *

link = Link(sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM1")
seq, t0 = 0, time.time()
nxt = t0
while True:
    now = time.time()
    if now >= nxt:
        ms = int((now - t0) * 1000) & 0xFFFFFFFF
        link.send(BCAST, MSG_PING, 0, seq, struct.pack("<I", ms))
        seq, nxt = (seq + 1) & 0xFFFF, nxt + 0.1
    for mac, mtype, src, rseq, pl in link.poll():
        if mtype == MSG_PONG and len(pl) == 8:
            role, state, vbat, up = struct.unpack("<BBHI", pl)
            print(
                f"{mac.hex(':')} id={src} role={role} state={state} "
                f"vbat={vbat} mV up={up / 1000:.1f} s"
            )
