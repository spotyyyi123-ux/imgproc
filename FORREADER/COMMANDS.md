📦 Сборка
bashcd ~/imgproc       # перейти в папку проекта

make               # собрать проект
make clean         # удалить результаты сборки
make clean && make # пересобрать с нуля
make test          # запустить unit-тесты (Unity)

🖼️ Запуск фильтров вручную
bash./imgproc test.png -gauss 5 out.png        # гауссово размытие, ядро 5x5
./imgproc test.png -gauss 9 out.png        # сильное размытие, ядро 9x9

./imgproc test.png -median 3 out.png       # медианный фильтр, ядро 3x3
./imgproc test.png -median 5 out.png       # медианный фильтр, ядро 5x5

./imgproc test.png -edges out.png          # детекция границ

./imgproc test.png -conv 3 out.png         # свёртка, ядро 3x3

./imgproc test.png -bright 50 1.0 out.png  # яркость +50
./imgproc test.png -bright -50 1.0 out.png # яркость -50
./imgproc test.png -bright 0 1.5 out.png   # контраст 1.5x
./imgproc test.png -bright 30 1.3 out.png  # яркость+контраст вместе

🧪 Скрипт автотестирования
bash./run_tests.sh                        # прогнать все фото из samples/
./run_tests.sh samples/test.png       # прогнать один конкретный файл

📁 Работа с файлами
bash# Скопировать фото из Windows в проект
cp /mnt/c/Users/Sergey/Pictures/photo.jpg ~/imgproc/samples/

# Открыть папку проекта в Проводнике Windows
explorer.exe .

# Открыть VS Code из папки проекта
code .

# Посмотреть все файлы проекта
ls ~/imgproc
ls ~/imgproc/samples/output/   # результаты скрипта

🔧 Если что-то пошло не так
bash# Нет прав на сохранение файлов в VS Code
sudo chown -R $USER:$USER ~/imgproc

# Проверить что программа собралась
ls ~/imgproc/imgproc

# Посмотреть содержимое файла
cat ~/imgproc/Makefile

# Проверить сколько строк в файле
wc -l ~/imgproc/src/filters.c

🗺️ Типичный сеанс работы
Каждый раз когда садишься за проект — такой порядок:
bashcd ~/imgproc        # 1. перейти в папку
code .              # 2. открыть VS Code
make                # 3. собрать после изменений
make test           # 4. проверить тесты
./run_tests.sh      # 5. визуальная проверка
explorer.exe .      # 6. посмотреть результаты