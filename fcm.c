#include "fcm.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>

// Вычисление расстояния между точкой и центроидом
static double distance(Point p, double* centroid) {
    extern int DIM;
    double s = 0.0;
    for (int d = 0; d < DIM; d++) {
        double diff = p.coord[d] - centroid[d];
        s += diff * diff;
    }
    return sqrt(s);
}

// Инициализация центроидов случайными точками
static void init_centroids(Point points[], int n, int k, double* centroids) {
    srand(time(NULL));
    
    extern int DIM;
    // Простая инициализация: выбираем k случайных точек
    for (int i = 0; i < k; i++) {
        int idx = rand() % n;
        for (int d = 0; d < DIM; d++) {
            centroids[i * DIM + d] = points[idx].coord[d];
        }
    }
}

// Инициализация матрицы принадлежности случайными значениями
static void init_membership(int n, int k, double* membership) {
    for (int i = 0; i < n; i++) {
        double sum = 0;
        for (int j = 0; j < k; j++) {
            membership[i * k + j] = (double)rand() / RAND_MAX;
            sum += membership[i * k + j];
        }
        // Нормализуем, чтобы сумма = 1
        for (int j = 0; j < k; j++) {
            membership[i * k + j] /= sum;
        }
    }
}

// Обновление центроидов
static void update_centroids(Point points[], int n, int k, double m, 
                            double* membership, double* centroids) {
    extern int DIM;
    for (int j = 0; j < k; j++) {
        double sum_den = 0;
        // временный массив для числителя по каждой координате
        double num[MAX_DIM];
        for (int d = 0; d < DIM; d++) num[d] = 0.0;

        for (int i = 0; i < n; i++) {
            double u_ij = membership[i * k + j];
            double u_ij_m = pow(u_ij, m);
            for (int d = 0; d < DIM; d++) {
                num[d] += u_ij_m * points[i].coord[d];
            }
            sum_den += u_ij_m;
        }
        
        if (sum_den > 0) {
            for (int d = 0; d < DIM; d++) {
                centroids[j * DIM + d] = num[d] / sum_den;
            }
        }
    }
}

// Обновление матрицы принадлежности
static void update_membership(Point points[], int n, int k, double m,
                             double* centroids, double* membership) {
    extern int DIM;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < k; j++) {
            double* cent_j = &centroids[j * DIM];
            double dist_ij = distance(points[i], cent_j);

            if (dist_ij < 1e-10) {
                for (int l = 0; l < k; l++) {
                    membership[i * k + l] = (l == j) ? 1.0 : 0.0;
                }
                break;
            }

            double sum = 0;
            for (int l = 0; l < k; l++) {
                double dist_il = distance(points[i], &centroids[l * DIM]);
                if (dist_il < 1e-10) {
                    sum = (l == j) ? 1.0 : 0.0;
                    break;
                }
                sum += pow(dist_ij / dist_il, 2.0 / (m - 1));
            }

            membership[i * k + j] = 1.0 / sum;
        }
    }
}

// Вычисление изменения матрицы принадлежности
static double membership_change(double* old_mem, double* new_mem, int n, int k) {
    double max_diff = 0;
    for (int i = 0; i < n * k; i++) {
        double diff = fabs(old_mem[i] - new_mem[i]);
        if (diff > max_diff) max_diff = diff;
    }
    return max_diff;
}

// Главная функция FCM
FCMResult* fcm(Point points[], int n, int k, double m, int max_iter, double tol) {
    if (n <= 0 || k <= 0 || k > n) {
        printf("Ошибка: некорректные параметры FCM (n=%d, k=%d)\n", n, k);
        return NULL;
    }
    
    FCMResult* result = (FCMResult*)malloc(sizeof(FCMResult));
    result->n = n;
    result->k = k;
    result->iterations = 0;
    
    // Выделяем память
    extern int DIM;
    result->centroids = (double*)malloc(sizeof(double) * k * DIM);
    result->membership = (double*)malloc(sizeof(double) * n * k);
    
    // Инициализация
    init_centroids(points, n, k, result->centroids);
    init_membership(n, k, result->membership);
    
    // Массив для старой матрицы принадлежности
    double* old_membership = (double*)malloc(sizeof(double) * n * k);
    
    // Итерации
    for (int iter = 0; iter < max_iter; iter++) {
        // Сохраняем старую матрицу
        memcpy(old_membership, result->membership, sizeof(double) * n * k);
        
        // Обновляем центроиды
        update_centroids(points, n, k, m, result->membership, result->centroids);
        
        // Обновляем матрицу принадлежности
        update_membership(points, n, k, m, result->centroids, result->membership);
        
        result->iterations = iter + 1;
        
        // Проверяем сходимость
        double change = membership_change(old_membership, result->membership, n, k);
        if (change < tol) {
            break;
        }
    }
    
    free(old_membership);
    return result;
}

// Освобождение памяти
void fcm_free(FCMResult* result) {
    if (result) {
        free(result->centroids);
        free(result->membership);
        free(result);
    }
}

// Получить кластер с максимальной принадлежностью
int fcm_get_cluster(FCMResult* result, int point_idx) {
    if (!result || point_idx < 0 || point_idx >= result->n) return -1;
    
    int best_cluster = 0;
    double best_membership = result->membership[point_idx * result->k + 0];
    
    for (int j = 1; j < result->k; j++) {
        double u = result->membership[point_idx * result->k + j];
        if (u > best_membership) {
            best_membership = u;
            best_cluster = j;
        }
    }
    
    return best_cluster;
}

// Вывод результатов
void fcm_print(FCMResult* result) {
    if (!result) return;
    
    printf("\n=== Результаты Fuzzy C-means ===\n");
    printf("Количество кластеров: %d\n", result->k);
    printf("Количество точек: %d\n", result->n);
    printf("Итераций: %d\n\n", result->iterations);
    
    // Вывод центроидов
    printf("Центроиды:\n");
    extern int DIM;
    for (int j = 0; j < result->k; j++) {
        printf("  Кластер %d: (", j);
        for (int d = 0; d < DIM; d++) {
            printf((d==0)?"%.2f":", %.2f", result->centroids[j * DIM + d]);
        }
        printf(")\n");
    }
    
    // Вывод принадлежности точек
    printf("\nПринадлежность точек (максимальная выделена):\n");
    for (int i = 0; i < result->n; i++) {
        printf("  Точка %d: ", i);
        for (int j = 0; j < result->k; j++) {
            double u = result->membership[i * result->k + j];
            int best = fcm_get_cluster(result, i);
            if (j == best) {
                printf("[%.2f] ", u);  // Выделяем максимальную
            } else {
                printf(" %.2f  ", u);
            }
        }
        printf("→ Кластер %d\n", fcm_get_cluster(result, i));
    }
}