#ifndef FCM_H
#define FCM_H

#include "point.h"
#include <stdlib.h>

// Структура результата Fuzzy C-means
typedef struct {
    double* centroids;      // Координаты центроидов (k * DIM массив)
    double* membership;     // Матрица принадлежности (n * k массив)
    int k;                  // Количество кластеров
    int n;                  // Количество точек
    int iterations;         // Сколько итераций потребовалось
} FCMResult;

// Функция Fuzzy C-means
// points - массив точек
// n - количество точек
// k - количество кластеров
// m - параметр "размытости" (обычно 2.0)
// max_iter - максимальное количество итераций
// tol - точность сходимости
FCMResult* fcm(Point points[], int n, int k, double m, int max_iter, double tol);

// Освобождение памяти
void fcm_free(FCMResult* result);

// Вывод результатов
void fcm_print(FCMResult* result);

// Получить номер кластера с максимальной принадлежностью для точки
int fcm_get_cluster(FCMResult* result, int point_idx);

#endif // FCM_H