#include <stdlib.h>
#include <math.h>
#include "image.h"

static int clamp(int value) {
    if (value < 0)   return 0;
    if (value > 255) return 255;
    return value;
}

/*
 * to_grayscale — конвертирует RGB изображение в grayscale.
 *
 * Возвращает новое изображение с channels=1.
 * Формула учитывает восприятие человеческого глаза:
 * зелёный воспринимается ярче всего, синий — темнее всего.
 */
static Image *to_grayscale(const Image *src) {
    Image *gray = image_create(src->width, src->height, 1);
    if (!gray) return NULL;

    for (int y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            int r = PIXEL(src, x, y, 0);
            int g = PIXEL(src, x, y, 1);
            int b = PIXEL(src, x, y, 2);

            /* Взвешенная сумма каналов */
            int value = (int)(0.299f*r + 0.587f*g + 0.114f*b);
            PIXEL(gray, x, y, 0) = (uint8_t)clamp(value);
        }
    }

    return gray;
}

/*
 * filter_edges — находит границы оператором Собеля.
 *
 * Алгоритм:
 *   1. Переводим в grayscale
 *   2. Применяем ядро Собеля по X и по Y
 *   3. Итог = sqrt(Gx² + Gy²), зажатый в 0..255
 *
 * Возвращает RGB изображение (серое, но трёхканальное)
 * чтобы его можно было сохранить как обычный PNG.
 */
Image *filter_edges(const Image *src) {
    /* Шаг 1: grayscale */
    Image *gray = to_grayscale(src);
    if (!gray) return NULL;

    /* Создаём выходное изображение — RGB чтобы PNG сохранился нормально */
    Image *dst = image_create(src->width, src->height, 3);
    if (!dst) { image_free(gray); return NULL; }

    /*
     * Ядра Собеля.
     * Gx реагирует на перепады слева-направо (вертикальные линии).
     * Gy реагирует на перепады сверху-вниз (горизонтальные линии).
     */
    int Gx[3][3] = {
        {-1,  0,  1},
        {-2,  0,  2},
        {-1,  0,  1}
    };
    int Gy[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        { 1,  2,  1}
    };

    /* Шаг 2 и 3: применяем оба ядра и вычисляем magnitude */
    for (int y = 0; y < gray->height; y++) {
        for (int x = 0; x < gray->width; x++) {
            float gx = 0.0f;
            float gy = 0.0f;

            /* Свёртка с каждым из двух ядер */
            for (int ky = -1; ky <= 1; ky++) {
                for (int kx = -1; kx <= 1; kx++) {
                    int nx = x + kx;
                    int ny = y + ky;

                    /* Граничные условия */
                    if (nx < 0) nx = 0;
                    if (ny < 0) ny = 0;
                    if (nx >= gray->width)  nx = gray->width  - 1;
                    if (ny >= gray->height) ny = gray->height - 1;

                    int pixel = PIXEL(gray, nx, ny, 0);
                    gx += pixel * Gx[ky + 1][kx + 1];
                    gy += pixel * Gy[ky + 1][kx + 1];
                }
            }

            /*
             * Сила границы = длина вектора градиента.
             * sqrtf из math.h — поэтому в Makefile нужен -lm.
             */
            int magnitude = clamp((int)sqrtf(gx*gx + gy*gy));

            /* Записываем в все три канала — получается серый RGB */
            PIXEL(dst, x, y, 0) = magnitude;
            PIXEL(dst, x, y, 1) = magnitude;
            PIXEL(dst, x, y, 2) = magnitude;
        }
    }

    image_free(gray);
    return dst;
}