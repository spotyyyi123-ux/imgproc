#include <stdlib.h>
#include <string.h>
#include "image.h"

/*
 * clamp — такая же как в brightness.c
 * В реальном проекте её стоит вынести в отдельный utils.c,
 * но пока дублируем для простоты.
 */
static int clamp(int value) {
    if (value < 0)   return 0;
    if (value > 255) return 255;
    return value;
}

/*
 * filter_convolve — применяет свёртку с произвольным ядром.
 *
 * kernel — одномерный массив размером ksize*ksize,
 *          хранящий ядро строка за строкой.
 * ksize  — размер ядра (3, 5, 7...), всегда нечётный,
 *          чтобы было чёткое центральное значение.
 *
 * Для каждого пикселя (x,y):
 *   1. Берём окрестность ksize x ksize вокруг него
 *   2. Умножаем каждый сосед на соответствующий элемент ядра
 *   3. Суммируем — это и есть новое значение пикселя
 */
Image *filter_convolve(const Image *src, const float *kernel, int ksize) {
    Image *dst = image_create(src->width, src->height, src->channels);
    if (!dst) return NULL;

    /*
     * half — "радиус" ядра.
     * Для ядра 3x3: half=1 (один пиксель в каждую сторону)
     * Для ядра 5x5: half=2
     */
    int half = ksize / 2;

    for (int y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            for (int c = 0; c < src->channels; c++) {
                float sum = 0.0f;

                /*
                 * Проходим по всем элементам ядра (ky, kx).
                 * ky, kx идут от -half до +half.
                 */
                for (int ky = -half; ky <= half; ky++) {
                    for (int kx = -half; kx <= half; kx++) {
                        /*
                         * Координаты соседнего пикселя.
                         * Используем clamp чтобы не выйти за границы —
                         * пиксели на краю "отражаются" от границы.
                         */
                        int nx = x + kx;
                        int ny = y + ky;

                        /* Зажимаем координаты в границы изображения */
                        if (nx < 0) nx = 0;
                        if (ny < 0) ny = 0;
                        if (nx >= src->width)  nx = src->width  - 1;
                        if (ny >= src->height) ny = src->height - 1;

                        /* Индекс в ядре: строка (ky+half), столбец (kx+half) */
                        float k = kernel[(ky + half) * ksize + (kx + half)];

                        sum += PIXEL(src, nx, ny, c) * k;
                    }
                }

                PIXEL(dst, x, y, c) = (uint8_t)clamp((int)sum);
            }
        }
    }

    return dst;
}