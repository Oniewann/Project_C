#ifndef POINT_H
#define POINT_H

#define MAX_DIM 3

typedef struct Point {
    double coord[MAX_DIM];
} Point;

// Текущая размерность (2 или 3). Определяется при чтении CSV.
extern int DIM;

#endif // POINT_H