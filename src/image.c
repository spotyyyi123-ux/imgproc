#include <stdio.h>
#include <stdlib.h>
#include "image.h"

/*
 * Подключаем stb_image.
 *
 * STB — header-only библиотека: весь код находится в .h файле.
 * Чтобы компилятор сгенерировал реализацию (а не только объявления),
 * нужно ОДИН РАЗ перед включением определить макрос STB_IMAGE_IMPLEMENTATION.
 * Это стандартный паттерн для header-only библиотек на C.
 */
#define STB_IMAGE_IMPLEMENTATION
#include "../libs/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../libs/stb_image_write.h"

/*
 * image_load — загружает PNG/JPG/BMP с диска в структуру Image.
 *
 * stbi_load() сама выделяет память и возвращает указатель на массив байт.
 * Мы оборачиваем его в нашу структуру Image для удобства.
 *
 * Параметр desired_channels=3 означает "всегда давай мне RGB",
 * даже если исходник — grayscale или RGBA. stb сконвертирует автоматически.
 */
Image *image_load(const char *path) {
    Image *img = malloc(sizeof(Image));  /* выделяем память под структуру */
    if (!img) {
        fprintf(stderr, "Ошибка: не удалось выделить память\n");
        return NULL;
    }

    /* stbi_load возвращает NULL если файл не найден или повреждён */
    img->data = stbi_load(path, &img->width, &img->height, &img->channels, 3);
    img->channels = 3;  /* мы всегда просим RGB */

    if (!img->data) {
        fprintf(stderr, "Ошибка загрузки изображения: %s\n", stbi_failure_reason());
        free(img);
        return NULL;
    }

    printf("Загружено: %s (%dx%d, %d канала)\n",
           path, img->width, img->height, img->channels);
    return img;
}

/*
 * image_create — создаёт пустое (чёрное) изображение.
 *
 * calloc в отличие от malloc обнуляет память — все пиксели будут 0 (чёрный).
 * Аргументы: количество элементов, размер одного элемента в байтах.
 */
Image *image_create(int width, int height, int channels) {
    Image *img = malloc(sizeof(Image));
    if (!img) return NULL;

    img->width    = width;
    img->height   = height;
    img->channels = channels;

    /* width * height пикселей, каждый по channels байт */
    img->data = calloc(width * height * channels, sizeof(uint8_t));
    if (!img->data) {
        free(img);
        return NULL;
    }

    return img;
}

/*
 * image_save — сохраняет изображение в PNG.
 *
 * stride = количество байт в одной строке изображения.
 * Нужен stb, чтобы знать, где заканчивается одна строка и начинается следующая.
 */
int image_save(const Image *img, const char *path) {
    int stride = img->width * img->channels;
    int result = stbi_write_png(path, img->width, img->height,
                                img->channels, img->data, stride);
    if (!result) {
        fprintf(stderr, "Ошибка сохранения: %s\n", path);
        return -1;
    }
    printf("Сохранено: %s\n", path);
    return 0;
}

/*
 * image_free — освобождает всю память, занятую изображением.
 *
 * Важно: data выделена через stbi_load (не через malloc),
 * поэтому освобождать нужно через stbi_image_free, а не free().
 * Саму структуру Image освобождаем через free().
 */
void image_free(Image *img) {
    if (!img) return;
    if (img->data) stbi_image_free(img->data);
    free(img);
}