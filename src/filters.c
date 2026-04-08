#include <stdlib.h>
#include <math.h>
#include "image.h"

/* ── Вспомогательные функции ── */

static int clamp(int value) {
    if (value < 0)   return 0;
    if (value > 255) return 255;
    return value;
}

/*
 * compare_int — функция сравнения для qsort.
 *
 * qsort из stdlib.h требует функцию вида int cmp(const void*, const void*).
 * Возвращает: отрицательное если a<b, 0 если равны, положительное если a>b.
 */
static int compare_int(const void *a, const void *b) {
    return (*(int*)a - *(int*)b);
}

/* ── Медианный фильтр ── */

/*
 * filter_median — убирает шум типа "соль и перец".
 *
 * kernel_size — размер окна (3, 5, 7...).
 * Чем больше — тем сильнее сглаживание, но медленнее работа.
 *
 * Алгоритм:
 *   Для каждого пикселя собираем все значения в окне kernel_size x kernel_size,
 *   сортируем их и берём среднее значение (медиану).
 */
Image *filter_median(const Image *src, int kernel_size) {
    Image *dst = image_create(src->width, src->height, src->channels);
    if (!dst) return NULL;

    int half = kernel_size / 2;
    int area = kernel_size * kernel_size; /* количество пикселей в окне */

    /* Буфер для значений пикселей окна — выделяем один раз */
    int *window = malloc(area * sizeof(int));
    if (!window) { image_free(dst); return NULL; }

    for (int y = 0; y < src->height; y++) {
        for (int x = 0; x < src->width; x++) {
            for (int c = 0; c < src->channels; c++) {
                int count = 0; /* сколько пикселей собрали в окно */

                /* Собираем пиксели из окрестности */
                for (int ky = -half; ky <= half; ky++) {
                    for (int kx = -half; kx <= half; kx++) {
                        int nx = x + kx;
                        int ny = y + ky;

                        /* Граничные пиксели — берём ближайший край */
                        if (nx < 0) nx = 0;
                        if (ny < 0) ny = 0;
                        if (nx >= src->width)  nx = src->width  - 1;
                        if (ny >= src->height) ny = src->height - 1;

                        window[count++] = PIXEL(src, nx, ny, c);
                    }
                }

                /* Сортируем окно и берём центральный элемент */
                qsort(window, count, sizeof(int), compare_int);
                PIXEL(dst, x, y, c) = (uint8_t)clamp(window[count / 2]);
            }
        }
    }

    free(window);
    return dst;
}

/* ── Гауссов фильтр ── */

/*
 * filter_gaussian — размытие с весами по закону Гаусса.
 *
 * kernel_size — размер ядра (3, 5, 7...).
 * sigma вычисляется автоматически как kernel_size / 6.0,
 * это стандартное соотношение.
 *
 * Шаги:
 *   1. Строим ядро Гаусса: для каждой позиции вычисляем e^(-(x²+y²)/(2σ²))
 *   2. Нормируем ядро (делим на сумму всех весов)
 *   3. Применяем свёртку с этим ядром через filter_convolve
 */
Image *filter_gaussian(const Image *src, int kernel_size) {
    int half  = kernel_size / 2;
    float sigma = kernel_size / 6.0f; /* чем больше ядро — тем сильнее размытие */

    /* Выделяем память под ядро */
    float *kernel = malloc(kernel_size * kernel_size * sizeof(float));
    if (!kernel) return NULL;

    /* Шаг 1: вычисляем веса Гаусса */
    float sum = 0.0f;
    for (int y = -half; y <= half; y++) {
        for (int x = -half; x <= half; x++) {
            /*
             * Формула Гаусса: e^(-(x²+y²) / (2σ²))
             * expf и powf — функции из math.h (поэтому нужен флаг -lm)
             */
            float value = expf(-(x*x + y*y) / (2.0f * sigma * sigma));
            kernel[(y + half) * kernel_size + (x + half)] = value;
            sum += value; /* накапливаем сумму для нормировки */
        }
    }

    /* Шаг 2: нормируем — делим каждый вес на сумму всех весов */
    for (int i = 0; i < kernel_size * kernel_size; i++) {
        kernel[i] /= sum;
    }

    /* Шаг 3: применяем свёртку с готовым ядром */
    Image *dst = filter_convolve(src, kernel, kernel_size);

    free(kernel);
    return dst;
}