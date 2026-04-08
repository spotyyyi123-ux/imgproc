#!/bin/bash
# ============================================================
# run_tests.sh — автоматический прогон всех фильтров
# Использование:
#   ./run_tests.sh             — обработать все фото из samples/
#   ./run_tests.sh photo.jpg   — обработать конкретный файл
# ============================================================

# Цвета для красивого вывода в терминале
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # сброс цвета

BINARY="./imgproc"          # наша программа
INPUT_DIR="samples"         # папка с входными изображениями
OUTPUT_DIR="samples/output" # папка для результатов

# Счётчики для итоговой статистики
TOTAL=0
PASSED=0
FAILED=0

# ── Проверки перед запуском ──────────────────────────────────

# Проверяем что программа собрана
if [ ! -f "$BINARY" ]; then
    echo -e "${RED}Ошибка: программа не найдена. Запусти 'make' сначала.${NC}"
    exit 1
fi

# Создаём папку для результатов если не существует
mkdir -p "$OUTPUT_DIR"

# ── Функция запуска одного теста ─────────────────────────────
#
# run_test <описание> <команда...>
# Запускает команду, выводит PASS или FAIL, обновляет счётчики.
#
run_test() {
    local description="$1"  # первый аргумент — описание теста
    shift                    # сдвигаем аргументы, теперь $@ = команда
    
    printf "  %-45s" "$description"  # выводим описание, выравниваем по 45 символов
    
    # Запускаем команду, прячем вывод программы (нам нужен только PASS/FAIL)
    if "$@" > /dev/null 2>&1; then
        echo -e "${GREEN}PASS${NC}"
        PASSED=$((PASSED + 1))
    else
        echo -e "${RED}FAIL${NC}"
        FAILED=$((FAILED + 1))
    fi
    
    TOTAL=$((TOTAL + 1))
}

# ── Функция обработки одного изображения ─────────────────────
process_image() {
    local input="$1"                          # полный путь к файлу
    local name=$(basename "$input" | sed 's/\.[^.]*$//') # имя без расширения
    local out="$OUTPUT_DIR/${name}"           # префикс для выходных файлов

    echo ""
    echo -e "${BLUE}═══════════════════════════════════════════${NC}"
    echo -e "${BLUE}  Изображение: $(basename $input)${NC}"
    echo -e "${BLUE}═══════════════════════════════════════════${NC}"

    # Гауссов фильтр с разными размерами ядра
    run_test "Гауссов фильтр  3x3" \
        $BINARY "$input" -gauss 3 "${out}_gauss_3.png"

    run_test "Гауссов фильтр  5x5" \
        $BINARY "$input" -gauss 5 "${out}_gauss_5.png"

    run_test "Гауссов фильтр  9x9" \
        $BINARY "$input" -gauss 9 "${out}_gauss_9.png"

    # Медианный фильтр
    run_test "Медианный фильтр 3x3" \
        $BINARY "$input" -median 3 "${out}_median_3.png"

    run_test "Медианный фильтр 5x5" \
        $BINARY "$input" -median 5 "${out}_median_5.png"

    # Детекция границ
    run_test "Детекция границ (Собель)" \
        $BINARY "$input" -edges "${out}_edges.png"

    # Свёртка с identity-ядром (изображение не меняется — тест инфраструктуры)
    run_test "Свёртка identity 3x3" \
        $BINARY "$input" -conv 3 "${out}_conv_identity.png"

    # Яркость
    run_test "Яркость +50" \
        $BINARY "$input" -bright 50 1.0 "${out}_bright_plus50.png"

    run_test "Яркость -50" \
        $BINARY "$input" -bright -50 1.0 "${out}_bright_minus50.png"

    # Контраст
    run_test "Контраст 1.5x" \
        $BINARY "$input" -bright 0 1.5 "${out}_contrast_1.5.png"

    run_test "Контраст 0.5x (низкий)" \
        $BINARY "$input" -bright 0 0.5 "${out}_contrast_0.5.png"

    # Комбинации
    run_test "Яркость +30 + контраст 1.3x" \
        $BINARY "$input" -bright 30 1.3 "${out}_bright30_contrast1.3.png"
}

# ── Главная логика ────────────────────────────────────────────

echo ""
echo -e "${YELLOW}╔══════════════════════════════════════════╗${NC}"
echo -e "${YELLOW}║     imgproc — тестирование фильтров      ║${NC}"
echo -e "${YELLOW}╚══════════════════════════════════════════╝${NC}"

# Если передан аргумент — обрабатываем только его
if [ "$1" != "" ]; then
    if [ ! -f "$1" ]; then
        echo -e "${RED}Файл не найден: $1${NC}"
        exit 1
    fi
    process_image "$1"
else
    # Иначе — все изображения из папки samples/
    # Ищем PNG и JPG файлы (не рекурсивно, только в samples/)
    images=$(find "$INPUT_DIR" -maxdepth 1 -type f \( -name "*.png" -o -name "*.jpg" -o -name "*.jpeg" \))
    
    if [ -z "$images" ]; then
        echo -e "${RED}Нет изображений в папке samples/${NC}"
        echo "Положи PNG или JPG файлы в папку samples/ и запусти снова."
        exit 1
    fi
    
    # Обрабатываем каждое найденное изображение
    for img in $images; do
        process_image "$img"
    done
fi

# ── Итоговая статистика ───────────────────────────────────────
echo ""
echo -e "${YELLOW}═══════════════════════════════════════════${NC}"
echo -e "  Всего тестов:  ${TOTAL}"
echo -e "  ${GREEN}Успешно:        ${PASSED}${NC}"

if [ $FAILED -gt 0 ]; then
    echo -e "  ${RED}Провалено:      ${FAILED}${NC}"
else
    echo -e "  Провалено:      ${FAILED}"
fi

echo -e "${YELLOW}═══════════════════════════════════════════${NC}"

if [ $FAILED -eq 0 ]; then
    echo -e "${GREEN}  Все тесты прошли успешно!${NC}"
    echo -e "  Результаты: ${OUTPUT_DIR}/"
else
    echo -e "${RED}  Есть ошибки!${NC}"
fi
echo ""