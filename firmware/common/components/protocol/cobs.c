#include "cobs.h"

size_t cobs_encode(const uint8_t *in, size_t len, uint8_t *out) {
  size_t out_idx = 1, code_idx = 0;
  uint8_t code = 1;
  for (size_t i = 0; i < len; i++) {
    if (in[i] == 0) {
      out[code_idx] = code;
      code_idx = out_idx++;
      code = 1;
    } else {
      out[out_idx++] = in[i];
      if (++code == 0xFF) {
        out[code_idx] = code;
        code_idx = out_idx++;
        code = 1;
      }
    }
  }
  out[code_idx] = code;
  return out_idx;
}

size_t cobs_decode(const uint8_t *in, size_t len, uint8_t *out) {
  size_t in_idx = 0, out_idx = 0;
  while (in_idx < len) {
    uint8_t code = in[in_idx];
    if (code == 0 || in_idx + code > len)
      return 0;
    in_idx++;
    for (uint8_t i = 1; i < code; i++)
      out[out_idx++] = in[in_idx++];
    if (code != 0xFF && in_idx < len)
      out[out_idx++] = 0;
  }
  return out_idx;
}
