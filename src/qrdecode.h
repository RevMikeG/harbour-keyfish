#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Returns payload length, zero for no readable code, or -1 on invalid input. */
int keyfish_qr_decode(const unsigned char *pixels, int width, int height,
                      unsigned char *out, size_t capacity);
#ifdef __cplusplus
}
#endif
