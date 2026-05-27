#include "kd_tree.h"
#include <stdio.h>
#include <float.h>
#include <stdlib.h>
#include <math.h>

void sort_points_by_axis(Point points[], int n, int axis) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (points[j].coord[axis] > points[j + 1].coord[axis]) {
                Point temp = points[j];
                points[j] = points[j + 1];
                points[j + 1] = temp;
            }
        }
    }
}

KDNode* createNode(Point point, int axis, int index) {
    KDNode* node = (KDNode*)malloc(sizeof(KDNode));
    if (!node) return NULL;
    node->point = point;
    node->index = index;
    node->axis = axis;
    node->left = NULL;
    node->right = NULL;
    return node;
}

typedef struct {
    Point point;
    int original_index;
} PointIndex;

static void sort_pointindex_by_axis(PointIndex points[], int n, int axis) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (points[j].point.coord[axis] > points[j + 1].point.coord[axis]) {
                PointIndex temp = points[j];
                points[j] = points[j + 1];
                points[j + 1] = temp;
            }
        }
    }
}

static KDNode* KD_build_indexed(PointIndex points[], int n, int depth) {
    if (n <= 0) return NULL;
    extern int DIM;
    int axis = depth % DIM;
    sort_pointindex_by_axis(points, n, axis);
    int mid = n / 2;
    KDNode* node = createNode(points[mid].point, axis, points[mid].original_index);
    node->left  = KD_build_indexed(points, mid, depth + 1);
    node->right = KD_build_indexed(points + mid + 1, n - mid - 1, depth + 1);
    return node;
}

KDNode* KD_build(Point points[], int n, int depth) {
    if (n <= 0) return NULL;
    PointIndex* indexed_points = (PointIndex*)malloc(sizeof(PointIndex) * n);
    if (!indexed_points) return NULL;
    for (int i = 0; i < n; i++) {
        indexed_points[i].point = points[i];
        indexed_points[i].original_index = i;
    }

    KDNode* root = KD_build_indexed(indexed_points, n, depth);
    free(indexed_points);
    return root;
}

KDNode* KD_insert(KDNode* root, Point p, int depth, int index) {
    if (root == NULL) {
        extern int DIM;
        return createNode(p, depth % DIM, index);
    }
    int axis = root->axis;
    extern int DIM;
    int nextAxis = (axis + 1) % DIM;
    if (p.coord[axis] < root->point.coord[axis]) {
        root->left = KD_insert(root->left, p, depth + 1, index);
        if (root->left) root->left->axis = nextAxis;
    } else {
        root->right = KD_insert(root->right, p, depth + 1, index);
        if (root->right) root->right->axis = nextAxis;
    }
    return root;
}

// Вспомогательная: найти точку с минимальной координатой по оси
static KDNode* find_min(KDNode* root, int axis, int depth) {
    if (root == NULL) return NULL;
    
    int current_axis = root->axis;
    KDNode* left_min = NULL;
    KDNode* right_min = NULL;
    KDNode* result = NULL;
    
    // Если текущая ось совпадает с искомой — минимум может быть только в левом поддереве
    if (current_axis == axis) {
        if (root->left == NULL) return root;
        return find_min(root->left, axis, depth + 1);
    }
    // Иначе минимум может быть в любом месте
    else {
        left_min = find_min(root->left, axis, depth + 1);
        right_min = find_min(root->right, axis, depth + 1);
        result = root;
        
        if (left_min != NULL && left_min->point.coord[axis] < result->point.coord[axis]) {
            result = left_min;
        }
        if (right_min != NULL && right_min->point.coord[axis] < result->point.coord[axis]) {
            result = right_min;
        }
        return result;
    }
}

// Вспомогательная: скопировать данные из одного узла в другой
static void copy_node(KDNode* dest, KDNode* src) {
    dest->point = src->point;
    dest->index = src->index;
}

// Forward declaration
KDNode* delete_recursive(KDNode* root, Point target, int depth);

// Рекурсивная функция удаления
KDNode* delete_recursive(KDNode* root, Point target, int depth) {
    if (root == NULL) return NULL;
    
    int axis = root->axis;
    
    // Нашли точку для удаления (сравнение с допуском для double)
    const double EPSILON = 1e-6;  // Точное совпадение
    int equal = 1;
    extern int DIM;
    for (int d = 0; d < DIM; d++) {
        if (fabs(root->point.coord[d] - target.coord[d]) >= EPSILON) { equal = 0; break; }
    }

    if (equal) {
        
        // Случай 1: Лист (нет детей)
        if (root->left == NULL && root->right == NULL) {
            free(root);
            return NULL;
        }
        
        // Случай 2: Есть правое поддерево
        if (root->right != NULL) {
            // Находим минимум в правом поддереве по текущей оси
            KDNode* min = find_min(root->right, axis, depth + 1);
            // Сохраняем координаты минимума
            Point min_point = min->point;
            // Копируем данные минимума в текущий узел
            copy_node(root, min);
            // Рекурсивно удаляем дубликат минимума используя сохраненные координаты
            root->right = delete_recursive(root->right, min_point, depth + 1);
        }
        // Случай 3: Только левое поддерево
        else if (root->left != NULL) {
            KDNode* min = find_min(root->left, axis, depth + 1);
            Point min_point = min->point;
            copy_node(root, min);
            root->left = delete_recursive(root->left, min_point, depth + 1);
            
            // Перестраиваем: левое поддерево становится правым
            root->right = root->left;
            root->left = NULL;
        }
        
        return root;
    }
    
    // Ищем в левой или правой ветке
    if (target.coord[axis] < root->point.coord[axis]) {
        root->left = delete_recursive(root->left, target, depth + 1);
    } else {
        root->right = delete_recursive(root->right, target, depth + 1);
    }
    
    return root;
}

// Публичная функция удаления
KDNode* KD_delete(KDNode* root, Point target, int depth) {
    return delete_recursive(root, target, depth);
}

void KD_free(KDNode* node) {
    if (node == NULL) return;
    KD_free(node->left);
    KD_free(node->right);
    free(node);
}

static double distance_sq(Point a, Point b) {
    extern int DIM;
    double s = 0.0;
    for (int d = 0; d < DIM; d++) {
        double diff = a.coord[d] - b.coord[d];
        s += diff * diff;
    }
    return s;
}

static KDNode* find_nearest_recursive(KDNode* root, Point target, KDNode* best, double* best_dist) {
    if (root == NULL) return best;
    double d = distance_sq(target, root->point);
    if (d < *best_dist) {
        *best_dist = d;
        best = root;
    }
    int axis = root->axis;
    KDNode* near = (target.coord[axis] < root->point.coord[axis]) ? root->left : root->right;
    KDNode* far  = (target.coord[axis] < root->point.coord[axis]) ? root->right : root->left;
    best = find_nearest_recursive(near, target, best, best_dist);
    double diff = target.coord[axis] - root->point.coord[axis];
    if (diff * diff < *best_dist) {
        best = find_nearest_recursive(far, target, best, best_dist);
    }
    return best;
}

KDNode* KD_nearest(KDNode* root, Point target) {
    if (root == NULL) return NULL;
    double best_dist = DBL_MAX;
    return find_nearest_recursive(root, target, NULL, &best_dist);
}

static void range_search_recursive(KDNode* root, Point target, double radius_sq, KDNode** result, int* count) {
    if (root == NULL) return;
    double d = distance_sq(target, root->point);
    if (d <= radius_sq) {
        result[*count] = root;
        (*count)++;
    }
    int axis = root->axis;
    KDNode* near = (target.coord[axis] < root->point.coord[axis]) ? root->left : root->right;
    KDNode* far  = (target.coord[axis] < root->point.coord[axis]) ? root->right : root->left;
    range_search_recursive(near, target, radius_sq, result, count);
    double diff = target.coord[axis] - root->point.coord[axis];
    if (diff * diff <= radius_sq) {
        range_search_recursive(far, target, radius_sq, result, count);
    }
}

KDNode** KD_range_search(KDNode* root, Point target, double radius, int* count) {
    if (root == NULL) { *count = 0; return NULL; }
    KDNode** result = (KDNode**)malloc(sizeof(KDNode*) * 1000);
    *count = 0;
    range_search_recursive(root, target, radius * radius, result, count);
    return result;
}

// Функция для подсчета количества узлов в дереве
int KD_count_nodes(KDNode* root) {
    if (root == NULL) return 0;
    return 1 + KD_count_nodes(root->left) + KD_count_nodes(root->right);
}

// Собирает точки в массив в произвольном порядке (preorder)
void KD_collect_points(KDNode* root, Point* out, int* idx) {
    if (root == NULL) return;
    out[*idx] = root->point;
    (*idx)++;
    KD_collect_points(root->left, out, idx);
    KD_collect_points(root->right, out, idx);
}

// Функция для удаления точки по ближайшему совпадению с проверкой tolerance
KDNode* KD_delete_by_nearest(KDNode* root, Point target, int depth, double tolerance) {
    if (root == NULL) return NULL;
    
    // Сначала найдем ближайшую точку
    KDNode* nearest = KD_nearest(root, target);
    
    if (nearest == NULL) return root;
    
    // Проверим, достаточно ли она близка
    double distance = sqrt(distance_sq(nearest->point, target));
    
    // Если расстояние больше tolerance - не удаляем
    if (distance > tolerance) {
        return root;
    }
    
    // Удаляем найденную точку
    return delete_recursive(root, nearest->point, depth);
}