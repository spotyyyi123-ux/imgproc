#ifndef IMAGE_H
#define IMAGE_H

#include <stdint.h>

typedef struct {
    uint8_t *data;
    int width;
    int height;
    int channels;
} Image;

#define PIXEL(img, x, y, c) \
    ((img)->data[((y) * (img)->width + (x)) * (img)->channels + (c)])

Image *image_load(const char *path);
int    image_save(const Image *img, const char *path);
void   image_free(Image *img);
Image *image_create(int width, int height, int channels);

Image *filter_median(const Image *src, int kernel_size);
Image *filter_gaussian(const Image *src, int kernel_size);
Image *filter_edges(const Image *src);
Image *filter_convolve(const Image *src, const float *kernel, int ksize);
Image *filter_brightness(const Image *src, int brightness, float contrast);

#endif