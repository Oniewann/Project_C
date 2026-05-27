#include "csv_reader.h"
#include <string.h>
#include "point.h"

// Определение глобальной размерности по умолчанию
int DIM = 2;

CSVData* csv_read(const char* filename) { // Чтение CSV-файла и загрузка точек
    FILE* file = fopen(filename, "r"); // Открываем файл для чтения
    if (!file) {
        printf("Ошибка: не удалось открыть файл '%s'\n", filename);
        return NULL;
    }
    
    CSVData* data = (CSVData*)malloc(sizeof(CSVData)); // Выделяем память для структуры CSVData
    data->count = 0; // Инициализируем количество точек
    data->points = NULL; // Инициализируем указатель на массив точек
    
    // Первый проход: считаем количество строк и определяем размерность по первой непустой строке
    char line[256]; // Буфер для чтения строк из файла
    int detected_dim = 0;
    int total_lines = 0;
    while (fgets(line, sizeof(line), file)) {
        if (strlen(line) <= 1) continue;
        int commas = 0;
        for (char* p = line; *p; p++) if (*p == ',') commas++;
        int this_dim = commas + 1;
        if (this_dim < 1 || this_dim > MAX_DIM) {
            printf("Ошибка: неподдерживаемая размерность строки CSV: %d\n", this_dim);
            fclose(file);
            free(data);
            return NULL;
        }
        if (detected_dim == 0) {
            detected_dim = this_dim;
        } else if (this_dim != detected_dim) {
            printf("Ошибка: смешанная размерность в CSV. Все строки должны быть %d-мерными.\n", detected_dim);
            fclose(file);
            free(data);
            return NULL;
        }
        total_lines++;
    }

    if (detected_dim == 0) {
        printf("Ошибка: CSV файл пуст или не содержит данных.\n");
        fclose(file);
        free(data);
        return NULL;
    }

    DIM = detected_dim;
    data->points = (Point*)malloc(sizeof(Point) * total_lines); // Выделяем память для массива точек
    
    // Второй проход: читаем данные
    rewind(file); // Возвращаемся в начало файла
    int i = 0;
    while (fgets(line, sizeof(line), file)) {
        if (strlen(line) <= 1) continue;
        int commas = 0;
        for (char* p = line; *p; p++) if (*p == ',') commas++;
        int this_dim = commas + 1;
        if (this_dim != DIM) {
            printf("Ошибка: смешанная размерность в CSV. Ожидается %d, но найдена %d.\n", DIM, this_dim);
            fclose(file);
            free(data->points);
            free(data);
            return NULL;
        }

        // Разбиваем по запятым
        char* tmp = strdup(line);
        char* token = strtok(tmp, ",\n\r");
        int col = 0;
        int ok = 1;
        while (token != NULL && col < DIM) {
            char* endptr = NULL;
            double v = strtod(token, &endptr);
            if (endptr == token) { ok = 0; break; }
            data->points[i].coord[col] = v;
            col++;
            token = strtok(NULL, ",\n\r");
        }
        free(tmp);
        if (!ok || col != DIM) {
            printf("Ошибка: неверный формат строки CSV в строке %d.\n", i + 1);
            fclose(file);
            free(data->points);
            free(data);
            return NULL;
        }
        i++;
    }
    
    fclose(file);
    data->count = i;  // Фактическое количество прочитанных точек
    return data;
}

void csv_free(CSVData* data) { // Освобождение памяти, выделенной для CSVData
    if (data) {
        free(data->points);
        free(data);
    }
}

void csv_print(CSVData* data) { // Вывод точек
    if (!data) return;
    printf("Всего точек: %d\n", data->count);
    for (int i = 0; i < data->count; i++) {
        printf("  [%d] (", i);
        for (int d = 0; d < DIM; d++) {
            printf((d==0)?"%.2f":", %.2f", data->points[i].coord[d]);
        }
        printf(")\n");
    }
}

// Перезаписать CSV-файл списком точек (x,y пер строке). Возвращает 0 при успехе.
int csv_write(const char* filename, Point* points, int count) {
    FILE* file = fopen(filename, "w");
    if (!file) return -1;
    for (int i = 0; i < count; i++) {
        if (DIM == 2) {
            fprintf(file, "%.2f,%.2f\n", points[i].coord[0], points[i].coord[1]);
        } else {
            fprintf(file, "%.2f,%.2f,%.2f\n", points[i].coord[0], points[i].coord[1], points[i].coord[2]);
        }
    }
    fclose(file);
    return 0;
}