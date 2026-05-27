# Robot Spatial

Проект на C для работы с точками в 2D и 3D-пространствах.

## Возможности

- Чтение CSV-файлов с точками
- Построение KD-дерева (`-kd_build`)
- Поиск ближайшей точки (`-kd_nearest`)
- Вставка точки и сохранение CSV (`-kd_insert`)
- Удаление точки и сохранение CSV (`-kd_delete`)
- Кластеризация DBSCAN (`-dbscan`)
- Кластеризация Fuzzy C-means (`-fcm`)

## Поддержка размерности

- Программа автоматически определяет размерность по первой непустой строке CSV.
- Формат файла должен быть однородным: все строки либо 2D (`x,y`), либо 3D (`x,y,z`).
- Смешанные размерности в одном файле не поддерживаются.

## Файлы примеров

- `points2d.csv` — 1000 строк 2D-точек
- `points3d.csv` — 1000 строк 3D-точек

## Сборка

```bash
make
```

## Примеры использования

### 2D

```bash
./robot_spatial points2d.csv -kd_build
./robot_spatial points2d.csv -kd_nearest 12.34,56.78
./robot_spatial points2d.csv -kd_insert 1.23,4.56
./robot_spatial points2d.csv -kd_delete 1.23,4.56
```

### 3D

```bash
./robot_spatial points3d.csv -kd_build
./robot_spatial points3d.csv -kd_nearest 1.11,2.22,3.33
./robot_spatial points3d.csv -kd_insert 4.44,5.55,6.66
./robot_spatial points3d.csv -kd_delete 4.44,5.55,6.66
```

### DBSCAN

```bash
./robot_spatial points2d.csv -dbscan 0.5,5
```

### FCM

```bash
./robot_spatial points3d.csv -fcm 3
```

## Примечания

- `csv_write` перезаписывает исходный CSV-файл точками текущей размерности.
- KD-дерево строится с учётом текущей размерности и сохраняет исходные индексы точек.
- Если в файле встречается строка с другой размерностью, программа завершится с ошибкой.
