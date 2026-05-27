#ifndef CSV_READER_H
#define CSV_READER_H

#include "point.h"
#include <stdio.h>
#include <stdlib.h>

// Структура для хранения данных из CSV
typedef struct {
    Point* points;
    int count;
} CSVData;

// Чтение CSV файла (формат: x,y на каждой строке)
CSVData* csv_read(const char* filename);

// Освобождение памяти
void csv_free(CSVData* data);

// Вывод данных
void csv_print(CSVData* data);

// Запись CSV: перезаписывает файл списком точек
int csv_write(const char* filename, Point* points, int count);

#endif // CSV_READER_H

