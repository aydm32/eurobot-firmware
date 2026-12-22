import binascii, struct
import serial
from cobs import cobs

TEAM = 0xA7
MSG_PING, MSG_PONG, MSG_CMD, MSG_ACK, MSG_TELEMETRY = 1, 2, 10, 11, 12
BCAST = b"\xff" * 6


def crc16(d):
    return binascii.crc_hqx(d, 0xFFFF)


class Link:
    def __init__(self, port, baud=921600):
        self.ser = serial.Serial()
        self.ser.port, self.ser.baudrate, self.ser.timeout = port, baud, 0.01
        self.ser.dtr = self.ser.rts = False
        self.ser.open()
        self.buf = bytearray()

    def send(self, mac, mtype, src, seq, payload=b""):
        body = struct.pack("<BBBBH", TEAM, mtype, src, len(payload), seq) + payload
        raw = mac + body + struct.pack("<H", crc16(body))
        raw += struct.pack("<H", crc16(raw))
        self.ser.write(cobs.encode(raw) + b"\x00")

    def poll(self):
        """Returns a list of (mac, type, src, seq, payload) for each valid frame."""
        out = []
        self.buf += self.ser.read(self.ser.in_waiting or 1)
        while 0 in self.buf:
            i = self.buf.index(0)
            chunk, self.buf = bytes(self.buf[:i]), self.buf[i + 1 :]
            if not chunk:
                continue
            try:
                raw = cobs.decode(chunk)
            except cobs.DecodeError:
                continue
            if len(raw) < 16 or crc16(raw[:-2]) != struct.unpack("<H", raw[-2:])[0]:
                continue
            mac, frame = raw[:6], raw[6:-2]
            team, mtype, src, ln, seq = struct.unpack("<BBBBH", frame[:6])
            if team != TEAM or len(frame) != 6 + ln + 2:
                continue
            if crc16(frame[:-2]) != struct.unpack("<H", frame[-2:])[0]:
                continue
            out.append((mac, mtype, src, seq, frame[6:-2]))
        return out
