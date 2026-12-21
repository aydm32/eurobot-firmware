#include "protocol.h"
#include "crc.h"
#include <string.h>

/**
 * @brief prepare the message to be transmitted
 *
 */
int proto_pack(uint8_t *out, size_t out_max, uint8_t type, uint8_t src,
               uint16_t seq, const void *payload, uint8_t len) {
  const size_t hs = sizeof(proto_hdr_t);
  size_t total = hs + len + 2;
  if (total > out_max)
    return -1;

  proto_hdr_t h = {PROTO_TEAM_ID, type, src, len, seq};
  memcpy(out, &h, hs);
  if (len)
    memcpy(out + hs, payload, len);

  uint16_t crc = crc16_ccitt(out, hs + len);
  out[hs + len] = crc & 0xFF;
  out[hs + len + 1] = crc >> 8;
  return (int)total;
}

/**
 * @brief Unpack the message to be used in the reciever
 *
 */
int proto_unpack(const uint8_t *in, size_t n, proto_hdr_t *h,
                 const uint8_t **payload) {
  const size_t hs = sizeof(proto_hdr_t);
  if (n < hs + 2)
    return -1;
  memcpy(h, in, hs);
  if (h->team != PROTO_TEAM_ID)
    return -2;
  if (n != hs + h->len + 2)
    return -3;
  uint16_t rx = (uint16_t)(in[n - 2] | (in[n - 1] << 8));
  if (rx != crc16_ccitt(in, n - 2))
    return -4;
  *payload = in + hs;
  return 0;
}
