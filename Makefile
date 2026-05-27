CC = gcc
CFLAGS = -Wall -g
TARGET = robot_spatial

# Все файлы с кодом
SRCS = main.c kd_tree.c dbscan.c csv_reader.c fcm.c

# Сборка
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) -lm

# Очистка (чтобы удалить скомпилированные файлы)
clean:
	rm -f $(TARGET)

.PHONY: all clean