#include "../src/qrdecode.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *rows[] = {
    "111111101111001110100011001111111",
    "100000100000100000011100101000001",
    "101110100110110011101101101011101",
    "101110101111001110101101101011101",
    "101110101110011000100011101011101",
    "100000101001110000010000001000001",
    "111111101010101010101010101111111",
    "000000001100001101110110000000000",
    "100010111011000011011101011111001",
    "111101001001010110100001000001111",
    "011010111010100101100111110111010",
    "110100011110101011110110100100001",
    "100101100100011011000011101001010",
    "111000011110000111000110001100100",
    "010000100100110101101001001001110",
    "100111010000100011110101001110011",
    "011000101110110001010010111011100",
    "001000010110000110101111010100111",
    "101001100010111100000111000111010",
    "001111000110100101001111100010010",
    "001110101111000011110010001110000",
    "110010001111010111000010011000110",
    "001000110100000100101101011010110",
    "001011011100011101100111011100000",
    "111001111000110001100111111111100",
    "000000001101101111000001100010100",
    "111111101011100101101110101010000",
    "100000100010111011110110100010000",
    "101110101101101000011100111111001",
    "101110100100000111000001011111100",
    "101110100101101110100100101010100",
    "100000100000110101111101010010000",
    "111111101101010011010111101101101",
};
int main(void) {
    const char expected[] = "otpauth://totp/Test:demo?secret=JBSWY3DPEHPK3PXP&issuer=Test";
    const int modules = sizeof(rows) / sizeof(rows[0]);
    const int scale = 5, border = 4, width = (modules + 2 * border) * scale;
    unsigned char *image = malloc((size_t)width * width);
    unsigned char out[2048] = {0};
    assert(image);
    memset(image, 255, (size_t)width * width);
    for (int y = 0; y < modules; ++y) for (int x = 0; x < modules; ++x)
        if (rows[y][x] == '1') for (int j = 0; j < scale; ++j) for (int i = 0; i < scale; ++i)
            image[((y + border) * scale + j) * width + (x + border) * scale + i] = 0;
    int n = keyfish_qr_decode(image, width, width, out, sizeof(out));
    assert(n == (int)strlen(expected));
    assert(memcmp(out, expected, (size_t)n) == 0);
    assert(keyfish_qr_decode(image, width, width, out, 4) == 0);
    assert(keyfish_qr_decode(image, 0, width, out, sizeof(out)) == -1);
    memset(image, 255, (size_t)width * width);
    assert(keyfish_qr_decode(image, width, width, out, sizeof(out)) == 0);
    free(image);
    puts("Synthetic QR decode tests passed");
}
