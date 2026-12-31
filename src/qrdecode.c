#include "qrdecode.h"
#include "../vendor/quirc/quirc.h"
#include <string.h>

static void wipe(void *ptr, size_t n)
{
    volatile unsigned char *p = (volatile unsigned char *)ptr;
    while (n--) *p++ = 0;
}

int keyfish_qr_decode(const unsigned char *pixels, int width, int height,
                      unsigned char *out, size_t capacity)
{
    struct quirc *qr;
    unsigned char *image;
    int result = 0;
    if (!pixels || !out || width <= 0 || height <= 0 || width > 4096 ||
        height > 4096 || capacity == 0) return -1;
    qr = quirc_new();
    if (!qr) return -1;
    if (quirc_resize(qr, width, height) < 0) { quirc_destroy(qr); return -1; }
    image = quirc_begin(qr, NULL, NULL);
    memcpy(image, pixels, (size_t)width * (size_t)height);
    quirc_end(qr);
    for (int i = 0; i < quirc_count(qr); ++i) {
        struct quirc_code code;
        struct quirc_data data;
        memset(&code, 0, sizeof(code));
        memset(&data, 0, sizeof(data));
        quirc_extract(qr, i, &code);
        if (quirc_decode(&code, &data) == QUIRC_SUCCESS && data.payload_len > 0 &&
            (size_t)data.payload_len <= capacity &&
            memchr(data.payload, 0, (size_t)data.payload_len) == NULL) {
            memcpy(out, data.payload, (size_t)data.payload_len);
            result = data.payload_len;
        }
        wipe(&data, sizeof(data));
        wipe(&code, sizeof(code));
        if (result) break;
    }
    wipe(image, (size_t)width * (size_t)height);
    quirc_destroy(qr);
    return result;
}
