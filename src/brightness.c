#include <stdlib.h>
#include "image.h"

static int clamp(int value) {
    if (value < 0)   return 0;
    if (value > 255) return 255;
    return value;
}

Image *filter_brightness(const Image *src, int brightness, float contrast) {
    Image *dst = image_create(src->width, src->height, src->channels);
    if (!dst) return NULL;

    for (int y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            for (int c = 0; c < src->channels; c++) {
                int pixel = PIXEL(src, x, y, c);
                int result = (int)((pixel - 128) * contrast + 128 + brightness);
                PIXEL(dst, x, y, c) = (uint8_t)clamp(result);
            }
        }
    }

    return dst;
}