---
title: LazyGrid
documentation_of: //String/LazyGrid.hpp
---

`LazyGrid<T>` はセル配列を所有し、変換を座標写像に合成します。多数の変換の間にセルを参照・更新する場合や、最後に一度だけ配列を取り出す場合に使えます。

```cpp
#include "String/LazyGrid.hpp"

LazyGrid<char> g({"abc", "def"});
g.rotate_cw();
g.shift(1, 0);
g(0, 0) = '#';
Grid<char> result = g.materialize();
```

`Grid<T>`、二次元ベクトル、文字列行、または高さ・幅・初期値から構築できます。`Grid<T>` から構築すると、その時点の見た目を原座標として扱います。左辺値の配列はコピーし、`std::move(grid)` なら配列の所有権を移せます。

`rotate(k)`、`rotate90`、`rotate180`、`rotate270`、`rotate_cw`、`rotate_ccw`、`transpose`、`left_right_flip`、`upside_down`、`flip_horizontal`、`flip_vertical`、`shift`、`parallel_shift` は `Grid` と同じ向き・引数順で、各操作に $O(1)$ 時間・追加空間を使います。`height`、`width`、`get_H`、`get_W`、`size`、`empty`、`in_bounds` で現在の形状を調べられます。

`operator()`、`get`、`set`、`original_to_current`、`current_to_original`、`offset_i`、`offset_j` は $O(1)$ 時間です。`LazyGrid<bool>` の可変アクセスは `std::vector<bool>` のプロキシを返します。`materialize()` は座標追跡とオフセットを保持した独立の `Grid<T>` を返し、時間・追加空間は $O(1+H+HW)$ です。
