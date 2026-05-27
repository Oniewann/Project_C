#ifndef DBSCAN_H
#define DBSCAN_H
#include "kd_tree.h"

// Структура для хранения результата кластеризации
typedef struct {
    int* labels;        // Метка кластера для каждой точки (-1 = шум)
    int num_points;     // Количество точек
    int num_clusters;   // Количество найденных кластеров
} DBSCANResult;

// Функция DBSCAN
// points - массив точек
// n - количество точек
// eps - радиус окрестности
// minPts - минимальное количество точек в кластере
// root - KD-дерево для поиска соседей
DBSCANResult* dbscan(Point points[], int n, double eps, int minPts, KDNode* root);

// Освобождение памяти
void dbscan_free(DBSCANResult* result);

// Вывод результатов
void dbscan_print(DBSCANResult* result);

#endif // DBSCAN_H