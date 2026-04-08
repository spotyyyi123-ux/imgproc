CC     = gcc
CFLAGS = -Wall -Wextra -g -Iinclude -Ilibs
LDFLAGS = -lm

SRCS = src/main.c src/image.c src/filters.c src/edges.c \
       src/convolution.c src/brightness.c

OBJS = $(SRCS:src/%.c=build/%.o)

TARGET = imgproc

all: build $(TARGET)

build:
	mkdir -p build

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

build/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build $(TARGET)
	rm -f samples/output/*.png

clean-output:
	rm -f samples/output/*.png
	@echo "Папка samples/output/ очищена"

# Сборка и запуск тестов
TEST_SRCS = tests/test_filters.c tests/unity.c \
            src/image.c src/filters.c src/edges.c \
            src/convolution.c src/brightness.c

test: $(TEST_SRCS)
	$(CC) $(CFLAGS) -Itests $(TEST_SRCS) -o build/test_runner $(LDFLAGS)
	./build/test_runner

.PHONY: all clean test build