#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "unity.h"

/*
 * Подключаем наш заголовок.
 * Путь ../include/ — потому что тесты лежат в tests/,
 * а include/ на уровень выше.
 */
#include "../include/image.h"

/* ── setUp и tearDown вызываются до/после каждого теста ── */
void setUp(void) {}
void tearDown(void) {}

/* ── Вспомогательная функция: создаём тестовый пиксель ── */
static Image *make_test_image(int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    Image *img = image_create(w, h, 3);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            PIXEL(img, x, y, 0) = r;
            PIXEL(img, x, y, 1) = g;
            PIXEL(img, x, y, 2) = b;
        }
    }
    return img;
}

/* ── Тест 1: image_create ── */
void test_image_create_size(void) {
    Image *img = image_create(100, 200, 3);

    TEST_ASSERT_NOT_NULL(img);           /* указатель не NULL */
    TEST_ASSERT_EQUAL_INT(100, img->width);
    TEST_ASSERT_EQUAL_INT(200, img->height);
    TEST_ASSERT_EQUAL_INT(3,   img->channels);

    image_free(img);
}

void test_image_create_zeroed(void) {
    /* calloc обнуляет память — все пиксели должны быть 0 (чёрный) */
    Image *img = image_create(10, 10, 3);
    TEST_ASSERT_NOT_NULL(img);

    TEST_ASSERT_EQUAL_INT(0, PIXEL(img, 0, 0, 0));
    TEST_ASSERT_EQUAL_INT(0, PIXEL(img, 5, 5, 1));
    TEST_ASSERT_EQUAL_INT(0, PIXEL(img, 9, 9, 2));

    image_free(img);
}

/* ── Тест 2: filter_brightness ── */
void test_brightness_increases(void) {
    /*
     * Создаём серое изображение (128, 128, 128).
     * После +50 яркости ожидаем (178, 178, 178).
     * Формула: (128-128)*1.0 + 128 + 50 = 178
     */
    Image *src = make_test_image(10, 10, 128, 128, 128);
    Image *dst = filter_brightness(src, 50, 1.0f);

    TEST_ASSERT_NOT_NULL(dst);
    TEST_ASSERT_EQUAL_INT(178, PIXEL(dst, 0, 0, 0));
    TEST_ASSERT_EQUAL_INT(178, PIXEL(dst, 5, 5, 1));

    image_free(src);
    image_free(dst);
}

void test_brightness_clamp_max(void) {
    /*
     * Белый пиксель (255) + яркость 100 = должно остаться 255, не 355.
     * Проверяем что clamp работает корректно.
     */
    Image *src = make_test_image(5, 5, 255, 255, 255);
    Image *dst = filter_brightness(src, 100, 1.0f);

    TEST_ASSERT_NOT_NULL(dst);
    TEST_ASSERT_EQUAL_INT(255, PIXEL(dst, 0, 0, 0));

    image_free(src);
    image_free(dst);
}

void test_brightness_clamp_min(void) {
    /*
     * Чёрный пиксель (0) - яркость 100 = должно остаться 0, не -100.
     */
    Image *src = make_test_image(5, 5, 0, 0, 0);
    Image *dst = filter_brightness(src, -100, 1.0f);

    TEST_ASSERT_NOT_NULL(dst);
    TEST_ASSERT_EQUAL_INT(0, PIXEL(dst, 0, 0, 0));

    image_free(src);
    image_free(dst);
}

/* ── Тест 3: filter_gaussian ── */
void test_gaussian_output_size(void) {
    /* Гауссов фильтр не должен менять размер изображения */
    Image *src = make_test_image(50, 50, 100, 150, 200);
    Image *dst = filter_gaussian(src, 3);

    TEST_ASSERT_NOT_NULL(dst);
    TEST_ASSERT_EQUAL_INT(src->width,    dst->width);
    TEST_ASSERT_EQUAL_INT(src->height,   dst->height);
    TEST_ASSERT_EQUAL_INT(src->channels, dst->channels);

    image_free(src);
    image_free(dst);
}

void test_gaussian_uniform_image(void) {
    /*
     * Если все пиксели одинаковые — гауссово размытие не должно
     * ничего менять (взвешенная сумма одинаковых значений = то же значение).
     */
    Image *src = make_test_image(20, 20, 100, 100, 100);
    Image *dst = filter_gaussian(src, 3);

    TEST_ASSERT_NOT_NULL(dst);
    /* Центральный пиксель — точно не на границе, должен быть ровно 100 */
    TEST_ASSERT_EQUAL_INT(100, PIXEL(dst, 10, 10, 0));

    image_free(src);
    image_free(dst);
}

/* ── Тест 4: filter_edges ── */
void test_edges_output_size(void) {
    Image *src = make_test_image(30, 40, 128, 128, 128);
    Image *dst = filter_edges(src);

    TEST_ASSERT_NOT_NULL(dst);
    TEST_ASSERT_EQUAL_INT(30, dst->width);
    TEST_ASSERT_EQUAL_INT(40, dst->height);
    TEST_ASSERT_EQUAL_INT(3,  dst->channels);

    image_free(src);
    image_free(dst);
}

void test_edges_uniform_is_black(void) {
    /*
     * На однородном изображении нет перепадов яркости.
     * Оператор Собеля должен дать 0 везде (чёрное изображение).
     */
    Image *src = make_test_image(20, 20, 128, 128, 128);
    Image *dst = filter_edges(src);

    TEST_ASSERT_NOT_NULL(dst);
    TEST_ASSERT_EQUAL_INT(0, PIXEL(dst, 10, 10, 0));

    image_free(src);
    image_free(dst);
}

/* ── Тест 5: filter_median ── */
void test_median_output_size(void) {
    Image *src = make_test_image(15, 15, 200, 100, 50);
    Image *dst = filter_median(src, 3);

    TEST_ASSERT_NOT_NULL(dst);
    TEST_ASSERT_EQUAL_INT(15, dst->width);
    TEST_ASSERT_EQUAL_INT(15, dst->height);

    image_free(src);
    image_free(dst);
}

/* ── main: запускаем все тесты ── */
int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_image_create_size);
    RUN_TEST(test_image_create_zeroed);
    RUN_TEST(test_brightness_increases);
    RUN_TEST(test_brightness_clamp_max);
    RUN_TEST(test_brightness_clamp_min);
    RUN_TEST(test_gaussian_output_size);
    RUN_TEST(test_gaussian_uniform_image);
    RUN_TEST(test_edges_output_size);
    RUN_TEST(test_edges_uniform_is_black);
    RUN_TEST(test_median_output_size);

    return UNITY_END();
}