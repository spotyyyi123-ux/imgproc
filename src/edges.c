#include <stdlib.h>
#include <math.h>
#include "image.h"

static int clamp(int v) {
    return v < 0 ? 0 : v > 255 ? 255 : v;
}

/*
 * to_grayscale — конвертирует RGB → grayscale (1 канал).
 * Формула учитывает восприятие глаза: зелёный ярче, синий темнее.
 */
static Image *to_grayscale(const Image *src) {
    Image *gray = image_create(src->width, src->height, 1);
    if (!gray) return NULL;

    for (int y = 0; y < src->height; y++)
        for (int x = 0; x < src->width; x++) {
            int r = PIXEL(src, x, y, 0);
            int g = PIXEL(src, x, y, 1);
            int b = PIXEL(src, x, y, 2);
            PIXEL(gray, x, y, 0) = clamp((int)(0.299f*r + 0.587f*g + 0.114f*b));
        }
    return gray;
}

/*
 * filter_edges — детекция границ оператором Собеля через filter_convolve().
 *
 * Шаг 1: RGB → grayscale
 * Шаг 2: filter_convolve(gray, sobel_x) → gx_img  (горизонтальные края)
 * Шаг 3: filter_convolve(gray, sobel_y) → gy_img  (вертикальные края)
 * Шаг 4: magnitude = sqrt(gx² + gy²) для каждого пикселя
 * Шаг 5: записываем magnitude в RGB (серое изображение)
 */
Image *filter_edges(const Image *src) {

    /* Шаг 1 */
    Image *gray = to_grayscale(src);
    if (!gray) return NULL;

    /*
     * Ядра Собеля.
     * sobel_x реагирует на вертикальные границы (перепад слева-направо).
     * sobel_y реагирует на горизонтальные границы (перепад сверху-вниз).
     */
    float sobel_x[9] = {
        -1,  0,  1,
        -2,  0,  2,
        -1,  0,  1
    };
    float sobel_y[9] = {
        -1, -2, -1,
         0,  0,  0,
         1,  2,  1
    };

    /* Шаги 2 и 3: два независимых прохода свёртки */
    Image *gx_img = filter_convolve(gray, sobel_x, 3);
    Image *gy_img = filter_convolve(gray, sobel_y, 3);
    image_free(gray); /* grayscale больше не нужен */

    if (!gx_img || !gy_img) {
        image_free(gx_img);
        image_free(gy_img);
        return NULL;
    }

    /* Шаги 4 и 5: вычисляем силу границы и пишем в RGB */
    Image *dst = image_create(src->width, src->height, 3);
    if (!dst) {
        image_free(gx_img);
        image_free(gy_img);
        return NULL;
    }

    for (int y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            /*
             * gx_img и gy_img — одноканальные (grayscale).
             * Берём канал 0.
             */
            float vx = PIXEL(gx_img, x, y, 0);
            float vy = PIXEL(gy_img, x, y, 0);

            /* Длина вектора градиента = сила границы */
            int mag = clamp((int)sqrtf(vx*vx + vy*vy));

            /* Пишем одинаковое значение во все 3 канала → серый PNG */
            PIXEL(dst, x, y, 0) = mag;
            PIXEL(dst, x, y, 1) = mag;
            PIXEL(dst, x, y, 2) = mag;
        }
    }

    image_free(gx_img);
    image_free(gy_img);
    return dst;
}