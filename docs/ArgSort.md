---
title: ArgSort
documentation_of: //Geometry/ArgSort.hpp
---

## 概要

原点から点を見たときの偏角順に並べます。`std::sort` の比較関数に `argcmp` を渡します。既定では $x$ 軸の正方向から反時計回りです。

## 使用例

```cpp
#include <algorithm>
#include <vector>
#include "Geometry/ArgSort.hpp"

using Point = std::pair<int, int>;
std::vector<Point> points = { {0, -1}, {-1, 0}, {0, 1}, {1, 0} };
std::sort(points.begin(), points.end(), argcmp<1, 0, false, int>);
// {(1,0), (0,1), (-1,0), (0,-1)}
```

## 仕様

非零ベクトルの偏角を $[0,2\pi)$ で比較します。

```cpp
template <int dx = 1, int dy = 0, bool cw = false, typename T = long long>
bool argcmp(const std::pair<T, T> a, const std::pair<T, T> b);
```

基準方向 $(dx,dy)$ は $(1,0),(0,1),(-1,0),(0,-1)$ のいずれかです。`cw` が真なら時計回り、偽なら反時計回りです。基準方向と同じ向きのベクトルの偏角は $0$ です。

`a` が `b` より先なら真を返します。同じ向きの非零ベクトルは比較上同値です。零ベクトルは非零ベクトルより先に置き、零ベクトル同士は同値とします。

## 制約と計算量

整数座標を使います。基準方向への内積、基準方向との外積、二つのベクトルの外積の途中結果は `__int128` に収めます。符号付き 64 ビット座標はこの範囲に入ります。比較の時間・追加空間はともに $O(1)$ です。
