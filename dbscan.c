#include "dbscan.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Глобальный массив для отслеживания посещённых точек
static int* g_visited = NULL;

// Рекурсивное расширение кластера
static void expand_cluster_recursive(
    Point points[],
    int point_idx,
    int* labels,
    int cluster_id,
    double eps,
    int minPts,
    KDNode* root
) {
    // Находим соседей текущей точки
    int neighbor_count = 0;
    KDNode** neighbors = KD_range_search(root, points[point_idx], eps, &neighbor_count); // Используем KD-дерево для поиска соседей
    
    // Обрабатываем каждого соседа
    for (int i = 0; i < neighbor_count; i++) {
        int neighbor_idx = neighbors[i]->index;  // Используем index из узла!
        
        if (!g_visited[neighbor_idx]) {
            g_visited[neighbor_idx] = 1;
            
            // Находим соседей этой точки
            int new_count = 0;
            KDNode** new_neighbors = KD_range_search(root, points[neighbor_idx], eps, &new_count);
            
            // Если это core point, рекурсивно расширяем кластер
            if (new_count >= minPts) {
                expand_cluster_recursive(points, neighbor_idx, labels, 
                                        cluster_id, eps, minPts, root);
            }
            
            free(new_neighbors);
        }
        
        // Добавляем точку в кластер, если она ещё не назначена
        if (labels[neighbor_idx] == -1) {
            labels[neighbor_idx] = cluster_id;
        }
    }
    
    free(neighbors);
}

// Главная функция DBSCAN
DBSCANResult* dbscan(Point points[], int n, double eps, int minPts, KDNode* root) {
    // Создаём структуру результата
    DBSCANResult* result = (DBSCANResult*)malloc(sizeof(DBSCANResult));
    result->num_points = n;
    result->num_clusters = 0;
    result->labels = (int*)malloc(sizeof(int) * n);
    
    // Инициализируем все точки как шум (-1)
    for (int i = 0; i < n; i++) {
        result->labels[i] = -1;
    }
    
    // Создаём и инициализируем массив посещённых точек
    g_visited = (int*)calloc(n, sizeof(int));
    
    // Создаём KD-дерево, если не передано
    int need_free_tree = 0;
    if (root == NULL) {
        root = KD_build(points, n, 0);
        need_free_tree = 1;
    }
    
    // Основной цикл DBSCAN
    for (int i = 0; i < n; i++) {
        if (g_visited[i]) continue;
        
        g_visited[i] = 1;
        
        // Находим соседей в радиусе eps
        int neighbor_count = 0;
        KDNode** neighbors = KD_range_search(root, points[i], eps, &neighbor_count);
        
        // Если недостаточно соседей — это шум
        if (neighbor_count < minPts) {
            result->labels[i] = -1;
            free(neighbors);
            continue;
        }
        
        // Создаём новый кластер
        int cluster_id = result->num_clusters;
        result->labels[i] = cluster_id;
        result->num_clusters++;
        
        // ← ВЫЗЫВАЕМ expand_cluster_recursive!
        expand_cluster_recursive(points, i, result->labels, cluster_id, 
                                eps, minPts, root);
        
        free(neighbors);
    }
    
    // Очищаем память
    if (need_free_tree) {
        KD_free(root);
    }
    
    free(g_visited);
    g_visited = NULL;
    
    return result;
}

// Освобождение памяти результата
void dbscan_free(DBSCANResult* result) {
    if (result) {
        free(result->labels);
        free(result);
    }
}

// Вывод результатов
void dbscan_print(DBSCANResult* result) {
    printf("\n=== Результаты DBSCAN ===\n");
    printf("Количество кластеров: %d\n", result->num_clusters);
    
    int noise_count = 0;
    for (int i = 0; i < result->num_points; i++) {
        if (result->labels[i] == -1) {
            noise_count++;
        }
    }
    printf("Шумовых точек: %d\n", noise_count);
    
    printf("\nМетки точек:\n");
    for (int i = 0; i < result->num_points; i++) {
        if (result->labels[i] == -1) {
            printf("  Точка %d: ШУМ\n", i);
        } else {
            printf("  Точка %d: Кластер %d\n", i, result->labels[i]);
        }
    }
}