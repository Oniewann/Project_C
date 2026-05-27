#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "kd_tree.h"
#include "dbscan.h"
#include "csv_reader.h"
#include "fcm.h"

// Парсинг параметра координат в формате "X,Y" или "X,Y,Z" в зависимости от DIM
int parse_coords(char* str, Point* out) {
    extern int DIM;
    char* tmp = strdup(str);
    char* token = strtok(tmp, ",\n\r");
    int col = 0;
    int ok = 1;
    while (token != NULL && col < DIM) {
        char* endptr = NULL;
        double v = strtod(token, &endptr);
        if (endptr == token) { ok = 0; break; }
        out->coord[col] = v;
        col++;
        token = strtok(NULL, ",\n\r");
    }
    free(tmp);
    if (!ok || col != DIM) return 0;
    return 1;
}

// Парсинг параметра в формате "EPS,MINPTS"
int parse_dbscan_params(char* str, double* eps, int* minpts) {
    char* comma = strchr(str, ',');
    if (!comma) return 0;
    
    *eps = atof(str);
    *minpts = atoi(comma + 1);
    return 1;
}

// Вывод структуры KD-дерева
void print_tree(KDNode* node, int depth, int max_depth) {
    if (node == NULL || depth > max_depth) return;
    
    // Отступы для визуализации уровней
    for (int i = 0; i < depth; i++) printf("  ");
    
    extern int DIM;
    printf("Глубина %d: (", depth);
    for (int d = 0; d < DIM; d++) {
        printf((d==0)?"%.1f":", %.1f", node->point.coord[d]);
    }
    printf("), ось=%d, индекс=%d\n", node->axis, node->index);
    
    print_tree(node->left, depth + 1, max_depth);
    print_tree(node->right, depth + 1, max_depth);
}

int main(int argc, char* argv[]) {
    // Проверка аргументов - минимум: файл + операция + параметры
    if (argc < 3) {
        printf("Использование:\n");
        printf("  ./robot_spatial <file.csv> -kd_build\n");
        printf("  ./robot_spatial <file.csv> -kd_nearest X,Y[,Z]\n");
        printf("  ./robot_spatial <file.csv> -kd_insert X,Y[,Z]\n");
        printf("  ./robot_spatial <file.csv> -kd_delete X,Y[,Z]\n");
        printf("  ./robot_spatial <file.csv> -dbscan EPS,MINPTS\n");
        printf("  ./robot_spatial <file.csv> -fcm N_CLUSTERS\n");
        printf("\nПримеры:\n");
        printf("  ./robot_spatial lidar.csv -kd_build\n");
        printf("  ./robot_spatial lidar.csv -kd_nearest 1.0,2.0\n");
        printf("  ./robot_spatial lidar.csv -dbscan 0.5,5\n");
        printf("  ./robot_spatial lidar.csv -fcm 3\n");
        return 1;
    }
    
    // Первый аргумент — CSV файл
    const char* filename = argv[1];
    const char* operation = argv[2];
    
    CSVData* csv = csv_read(filename);
    if (!csv) {
        printf("Ошибка: не удалось загрузить файл '%s'\n", filename);
        return 1;
    }
    
    printf("=== Robot Spatial ===\n");
    printf("Загружено точек из '%s': %d\n\n", filename, csv->count);
    
    // Строим KD-дерево для операций
    KDNode* root = NULL;
    if (strcmp(operation, "-kd_build") == 0 || strcmp(operation, "-kd_nearest") == 0 || strcmp(operation, "-kd_insert") == 0 || strcmp(operation, "-kd_delete") == 0 || strcmp(operation, "-dbscan") == 0) {
        root = KD_build(csv->points, csv->count, 0);
        if (!root) {
            printf("Ошибка: не удалось построить KD-дерево\n");
            csv_free(csv);
            return 1;
        }
    }
    
    // ========== -kd_nearest X,Y ==========
    if (strcmp(operation, "-kd_nearest") == 0) {
        if (argc < 4) {
            printf("Ошибка: укажите координаты в формате X,Y\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        
        Point target;
        if (!parse_coords(argv[3], &target)) {
            printf("Ошибка: неверный формат координат. Используйте X,Y[,Z]\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        printf("Поиск ближайшей точки к (");
        for (int d = 0; d < DIM; d++) printf((d==0)?"%.2f":", %.2f", target.coord[d]);
        printf(")\n");

        KDNode* nearest = KD_nearest(root, target);
        if (nearest) {
            printf("Результат: (");
            for (int d = 0; d < DIM; d++) printf((d==0)?"%.2f":", %.2f", nearest->point.coord[d]);
            printf(")\n");
            printf("Индекс точки: %d\n", nearest->index);
            double dist_sq = 0.0;
            for (int d = 0; d < DIM; d++) {
                double diff = target.coord[d] - nearest->point.coord[d];
                dist_sq += diff * diff;
            }
            printf("Расстояние: %.2f\n", sqrt(dist_sq));
        } else {
            printf("Ошибка: не найдена ближайшая точка\n");
        }
    }
    
    // ========== -kd_insert X,Y ==========
    else if (strcmp(operation, "-kd_insert") == 0) {
        if (argc < 4) {
            printf("Ошибка: укажите координаты в формате X,Y\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        
        Point new_point;
        if (!parse_coords(argv[3], &new_point)) {
            printf("Ошибка: неверный формат координат. Используйте X,Y[,Z]\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        printf("Вставка новой точки (");
        for (int d = 0; d < DIM; d++) printf((d==0)?"%.2f":", %.2f", new_point.coord[d]);
        printf(")\n");
        
        root = KD_insert(root, new_point, 0, csv->count);
        printf("Точка успешно вставлена\n");

        // Сохраняем дерево обратно в CSV
        {
            int n = KD_count_nodes(root);
            Point* pts = (Point*)malloc(sizeof(Point) * n);
            int idx = 0;
            KD_collect_points(root, pts, &idx);
            if (idx != n) n = idx;
            if (csv_write(filename, pts, n) == 0) {
                printf("CSV перезаписан: %s\n", filename);
                free(csv->points);
                csv->points = pts;
                csv->count = n;
            } else {
                printf("Ошибка: не удалось записать CSV. Файл не изменён.\n");
                free(pts);
            }
            printf("Новый размер дерева: %d точек\n", n);
        }
    }

        // ========== -kd_delete X,Y ==========
        else if (strcmp(operation, "-kd_delete") == 0) {
        if (argc < 4) {
            printf("Ошибка: укажите координаты в формате X,Y\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        Point target;
        if (!parse_coords(argv[3], &target)) {
            printf("Ошибка: неверный формат координат. Используйте X,Y[,Z]\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        int count_before = KD_count_nodes(root);
        printf("Удаление точки (");
        for (int d = 0; d < DIM; d++) printf((d==0)?"%.2f":", %.2f", target.coord[d]);
        printf(")...\n");
        
        // Находим ближайшую точку с tolerance = 0.1
        KDNode* nearest = KD_nearest(root, target);
        if (nearest != NULL) {
            double dist_sq = 0.0;
            for (int d = 0; d < DIM; d++) {
                double diff = nearest->point.coord[d] - target.coord[d];
                dist_sq += diff * diff;
            }
            double distance = sqrt(dist_sq);
            printf("Ближайшая точка: (");
            for (int d = 0; d < DIM; d++) printf((d==0)?"%.2f":", %.2f", nearest->point.coord[d]);
            printf("), расстояние: %.4f\n", distance);

            if (distance <= 0.1) {
                printf("Точка найдена в пределах допуска, удаляю...\n");
                root = delete_recursive(root, nearest->point, 0);
            } else {
                printf("Точка не найдена (расстояние > 0.1)\n");
            }
        } else {
            printf("✗ Точка не найдена в дереве\n");
        }
        
        int count_after = KD_count_nodes(root);
        if (count_after < count_before) {
            printf("✓ Точка успешно удалена!\n");

            // Сохраняем дерево обратно в CSV
            int n = KD_count_nodes(root);
            Point* pts = (Point*)malloc(sizeof(Point) * n);
            int idx = 0;
            KD_collect_points(root, pts, &idx);
            if (idx != n) n = idx;
            if (csv_write(filename, pts, n) == 0) {
                printf("CSV перезаписан: %s\n", filename);
                free(csv->points);
                csv->points = pts;
                csv->count = n;
            } else {
                printf("Ошибка: не удалось записать CSV. Файл не изменён.\n");
                free(pts);
            }
        }
    }
    
    // ========== -dbscan EPS,MINPTS ==========
    else if (strcmp(operation, "-dbscan") == 0) {
        if (argc < 4) {
            printf("Ошибка: укажите параметры в формате EPS,MINPTS\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        
        double eps;
        int minPts;
        if (!parse_dbscan_params(argv[3], &eps, &minPts)) {
            printf("Ошибка: неверный формат параметров. Используйте EPS,MINPTS\n");
            csv_free(csv);
            KD_free(root);
            return 1;
        }
        
        printf("Запуск DBSCAN с параметрами:\n");
        printf("  eps: %.2f\n  minPts: %d\n\n", eps, minPts);
        
        DBSCANResult* result = dbscan(csv->points, csv->count, eps, minPts, root);
        dbscan_print(result);
        dbscan_free(result);
    }
    
    // ========== -kd_build ==========
    else if (strcmp(operation, "-kd_build") == 0) {
        printf("--- KD-дерево (структура) ---\n");
        int max_depth = (csv->count > 50) ? 4 : 10;
        print_tree(root, 0, max_depth);
        if (csv->count > 50) {
            printf("(Показаны только первые %d уровней для больших деревьев)\n", max_depth);
        }
    }

    // ========== -fcm N_CLUSTERS ==========
    else if (strcmp(operation, "-fcm") == 0) {
        if (argc < 4) {
            printf("Ошибка: укажите количество кластеров\n");
            csv_free(csv);
            return 1;
        }
        
        int k = atoi(argv[3]);
        if (k <= 0) {
            printf("Ошибка: количество кластеров должно быть положительным числом\n");
            csv_free(csv);
            return 1;
        }
        
        printf("Запуск Fuzzy C-means с количеством кластеров: %d\n", k);
        
        FCMResult* fcm_result = fcm(csv->points, csv->count, k, 2.0, 100, 1e-4);
        fcm_print(fcm_result);
        fcm_free(fcm_result);
    }
    
    // ========== Неизвестная операция ==========
    else {
        printf("Ошибка: неизвестная операция '%s'\n", operation);
        printf("Доступные операции: -kd_build, -kd_nearest, -kd_insert, -kd_delete, -dbscan, -fcm\n");        
        csv_free(csv);
        if (root) KD_free(root);
        return 1;
    }
    
    // Очистка памяти
    if (root) KD_free(root);
    csv_free(csv);
    
    printf("\n=== Готово ===\n");
    return 0;
}