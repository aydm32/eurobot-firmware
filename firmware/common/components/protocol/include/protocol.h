#pragma once
#include <stddef.h>
#include <stdint.h>

#define PROTO_TEAM_ID 0xA7 // packets with another team byte are dropped

typedef enum { MSG_PING = 1, MSG_PONG = 2 } msg_type_t;

typedef struct __attribute__((packed)) {
  uint8_t team;
  uint8_t type;
  uint8_t src; // robot ID
  uint8_t len; // payload length
  uint16_t seq;
} proto_hdr_t; // 6 bytes; on the wire: header + payload + crc16

// returns the frame length, or -1 if the buffer is too small
int proto_pack(uint8_t *out, size_t out_max, uint8_t type, uint8_t src,
               uint16_t seq, const void *payload, uint8_t len);

// returns 0 if OK, <0 if the frame is bad (size, team, length, CRC)
int proto_unpack(const uint8_t *in, size_t n, proto_hdr_t *hdr,
                 const uint8_t **payload);
