#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"

/*
 * print_usage — выводит справку по использованию программы.
 * argv[0] — это имя самого исполняемого файла (например, ./imgproc).
 */
static void print_usage(const char *prog) {
    fprintf(stderr,
        "Использование:\n"
        "  %s <вход> -median  <размер_ядра>  <выход>\n"
        "  %s <вход> -gauss   <размер_ядра>  <выход>\n"
        "  %s <вход> -edges                  <выход>\n"
        "  %s <вход> -conv    <размер_ядра>  <выход>\n"
        "  %s <вход> -bright  <яркость> <контраст> <выход>\n"
        "\nПримеры:\n"
        "  %s photo.png -gauss 5 result.png\n"
        "  %s photo.png -edges result.png\n"
        "  %s photo.png -bright 30 1.5 result.png\n",
        prog, prog, prog, prog, prog, prog, prog, prog);
}

int main(int argc, char *argv[]) {
    /*
     * argc — количество аргументов командной строки (включая имя программы).
     * argv — массив строк: argv[0]=программа, argv[1]=первый аргумент, и т.д.
     *
     * Минимум нам нужно: ./imgproc вход -операция выход = 4 аргумента.
     */
    if (argc < 4) {
        print_usage(argv[0]);
        return 1;  /* ненулевой код = ошибка */
    }

    const char *input_path  = argv[1];
    const char *operation   = argv[2];

    /* Загружаем входное изображение */
    Image *src = image_load(input_path);
    if (!src) return 1;

    Image *dst = NULL;  /* результат — заполним в зависимости от операции */

    /* strcmp возвращает 0 если строки равны */
    if (strcmp(operation, "-median") == 0) {
        if (argc < 5) { fprintf(stderr, "Нужен размер ядра\n"); goto cleanup; }
        int ksize = atoi(argv[3]);  /* atoi: строку "5" → число 5 */
        dst = filter_median(src, ksize);
        /* выходной файл — последний аргумент */
        if (dst) image_save(dst, argv[4]);

    } else if (strcmp(operation, "-gauss") == 0) {
        if (argc < 5) { fprintf(stderr, "Нужен размер ядра\n"); goto cleanup; }
        int ksize = atoi(argv[3]);
        dst = filter_gaussian(src, ksize);
        if (dst) image_save(dst, argv[4]);

    } else if (strcmp(operation, "-edges") == 0) {
        dst = filter_edges(src);
        if (dst) image_save(dst, argv[3]);

    } else if (strcmp(operation, "-conv") == 0) {
        /*
         * Пример ядра свёртки: тождественное (identity kernel).
         * Не меняет изображение — полезно для теста инфраструктуры.
         * Позже пользователь сможет задавать своё ядро через файл.
         */
        if (argc < 5) { fprintf(stderr, "Нужен размер ядра\n"); goto cleanup; }
        int ksize = atoi(argv[3]);
        int total = ksize * ksize;
        float *kernel = calloc(total, sizeof(float));
        /* центральный элемент = 1.0 → identity */
        kernel[total / 2] = 1.0f;
        dst = filter_convolve(src, kernel, ksize);
        free(kernel);
        if (dst) image_save(dst, argv[4]);

    } else if (strcmp(operation, "-bright") == 0) {
        if (argc < 6) { fprintf(stderr, "Нужны яркость и контраст\n"); goto cleanup; }
        int   brightness = atoi(argv[3]);
        float contrast   = atof(argv[4]);  /* atof: строку "1.5" → 1.5 */
        dst = filter_brightness(src, brightness, contrast);
        if (dst) image_save(dst, argv[5]);

    } else {
        fprintf(stderr, "Неизвестная операция: %s\n", operation);
        print_usage(argv[0]);
    }

cleanup:
    image_free(src);
    image_free(dst);
    return 0;
}