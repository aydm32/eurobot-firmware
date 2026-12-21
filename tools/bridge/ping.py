#!/usr/bin/env python3
import binascii, struct, sys, time
import serial
from cobs import cobs

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"
TEAM, MSG_PING, MSG_PONG = 0xA7, 1, 2
BCAST, ME = b"\xff" * 6, 0


def crc16(d):  # same CRC-16/CCITT-FALSE as the firmware
    return binascii.crc_hqx(d, 0xFFFF)


def make_frame(mtype, src, seq, payload=b""):
    body = struct.pack("<BBBBH", TEAM, mtype, src, len(payload), seq) + payload
    return body + struct.pack("<H", crc16(body))


def to_dongle(mac, frame):
    raw = mac + frame
    raw += struct.pack("<H", crc16(raw))
    return cobs.encode(raw) + b"\x00"


def parse(raw):
    if len(raw) < 6 + 8 + 2 or crc16(raw[:-2]) != struct.unpack("<H", raw[-2:])[0]:
        return None
    mac, frame = raw[:6], raw[6:-2]
    team, mtype, src, ln, seq = struct.unpack("<BBBBH", frame[:6])
    if team != TEAM or len(frame) != 6 + ln + 2:
        return None
    if crc16(frame[:-2]) != struct.unpack("<H", frame[-2:])[0]:
        return None
    return mac, mtype, src, seq, frame[6:-2]


def now_us():
    return int(time.time() * 1e6) & 0xFFFFFFFF


ser = serial.Serial()
ser.port, ser.baudrate, ser.timeout = PORT, 921600, 0.01
ser.dtr = ser.rts = False  # avoid resetting the ESP32-S3 when opening
ser.open()

buf, seq, next_ping = bytearray(), 0, time.time()
while True:
    if time.time() >= next_ping:
        ser.write(
            to_dongle(BCAST, make_frame(MSG_PING, ME, seq, struct.pack("<I", now_us())))
        )
        seq, next_ping = (seq + 1) & 0xFFFF, next_ping + 0.2
    buf += ser.read(512)
    while 0 in buf:
        i = buf.index(0)
        chunk, buf = bytes(buf[:i]), buf[i + 1 :]
        if not chunk:
            continue
        try:
            r = parse(cobs.decode(chunk))
        except cobs.DecodeError:
            r = None
        if not r:
            print("bad frame")
            continue
        mac, mtype, src, rseq, pl = r
        line = f"{mac.hex(':')} id={src} {'PING' if mtype == MSG_PING else 'PONG'} seq={rseq}"
        if mtype == MSG_PONG and len(pl) == 4:
            line += f" rtt={((now_us() - struct.unpack('<I', pl)[0]) & 0xFFFFFFFF) / 1000:.1f} ms"
        print(line)
