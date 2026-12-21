#pragma once
#include <stddef.h>
#include <stdint.h>

// Encoded size is at most len + len/254 + 1 (the 0x00 delimiter is not
// included).
size_t cobs_encode(const uint8_t *in, size_t len, uint8_t *out);
// Returns the decoded length, or 0 on error. Input and output must be different
// buffers.
size_t cobs_decode(const uint8_t *in, size_t len, uint8_t *out);
