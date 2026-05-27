#ifndef KD_TREE_H
#define KD_TREE_H
#include "point.h"
#include <stdlib.h>

typedef struct KDNode {
    Point point;
    int index;
    int axis;
    struct KDNode* left;
    struct KDNode* right;
} KDNode;

// Функция для создания нового узла KD-дерева
KDNode* createNode(Point point, int axis, int index);

// Функция для построения KD-дерева из массива точек
KDNode* KD_build(Point points[], int n, int depth);

// Функция для вставки новой точки в KD-дерево
KDNode* KD_insert(KDNode* root, Point p, int depth, int index);

void KD_free(KDNode* node);

// Функция для поиска ближайшей точки в KD-дереве
KDNode* KD_nearest(KDNode* root, Point target);

// Функция для поиска всех точек в радиусе от целевой точки
KDNode** KD_range_search(KDNode* root, Point target, double radius, int* count);

// Функция для удаления точки из KD-дерева
KDNode* KD_delete(KDNode* root, Point target, int depth);

// Внутренняя функция удаления
KDNode* delete_recursive(KDNode* root, Point target, int depth);

// Функция для поиска ближайшей точки с проверкой точного совпадения
KDNode* KD_delete_by_nearest(KDNode* root, Point target, int depth, double tolerance);

// Собрать все точки из KD-дерева в массив (out должен быть длины >= KD_count_nodes(root))
void KD_collect_points(KDNode* root, Point* out, int* idx);

// Функция для подсчета количества узлов в дереве
int KD_count_nodes(KDNode* root);

#endif // KD_TREE_H