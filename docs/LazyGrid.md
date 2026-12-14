---
title: LazyGrid
documentation_of: //String/LazyGrid.hpp
---

`LazyGrid<T>` はセル配列を所有し、回転・反転・シフトを配列には反映せず座標写像に合成します。変換が $O(1)$ なので、変換を何度も重ねる間にセルを参照・更新する場合や、最後に一度だけ配列が必要な場合に向きます。

## 使い分け

| 状況 | 使うもの |
| --- | --- |
| 変換回数が多く、途中で参照するセルは少ない | `LazyGrid`（各変換 $O(1)$） |
| 変換のたびに盤面全体を走査する、切り出し・検索・入出力・比較も使う | `Grid` |
| 変換後の盤面を `Grid` として使いたい | `materialize()` で一度だけ取り出す |

`LazyGrid` には `Grid` の入出力、`subgrid`、`pad`、検索、比較などはありません。必要なら `materialize()` で `Grid<T>` にしてから使います。

## 使用例

```cpp
#include "String/LazyGrid.hpp"

LazyGrid<char> g({"abc", "def"});
g.rotate_cw();       // 見た目は "da", "eb", "fc"
g.shift(1, 0);       // 1 行下へ循環。見た目は "fc", "da", "eb"
g(0, 0) = '#';       // 現在の座標 (0, 0) を更新
Grid<char> result = g.materialize();  // "#c", "da", "eb"
```

座標は現在の見た目に対する $0$ 始まりの行・列です。更新は元の配列の対応するマスに書き込まれます。

## 構築と API

`Grid<T>`、二次元ベクトル、文字列行、または高さ・幅・初期値から構築できます。`Grid<T>` から構築すると、その時点の見た目を原座標として扱います。左辺値の配列はコピーし、`std::move(grid)` なら配列の所有権を移せます。

`rotate(k)`、`rotate90`、`rotate180`、`rotate270`、`rotate_cw`、`rotate_ccw`、`transpose`、`left_right_flip`、`upside_down`、`flip_horizontal`、`flip_vertical`、`shift`、`parallel_shift` は `Grid` と同じ向き・引数順で、各操作に $O(1)$ 時間・追加空間を使います。`rotate90` は反時計回り、`rotate270` と `rotate_cw` は時計回りです。`height`、`width`、`get_H`、`get_W`、`size`、`empty`、`in_bounds` で現在の形状を調べられます。

`operator()`、`get`、`set`、`original_to_current`、`current_to_original`、`offset_i`、`offset_j` は $O(1)$ 時間です。`operator()`、`get`、`set`、`current_to_original` には現在の盤面の範囲内の座標を渡します。`original_to_current` は現在ではなく、構築時（原座標）の範囲内の座標を要求します。転置や回転で縦横が入れ替わった後は、両者の範囲が異なります。違反は座標変換内の `assert` で検出されますが、`NDEBUG` 下では検査されず、動作は保証されません。`in_bounds`、`height`、`width`、`offset_i`、`offset_j` に座標の前提はありません。`LazyGrid<bool>` の可変アクセスは `std::vector<bool>` のプロキシを返します。

`materialize()` は現在の見た目を並べた独立の `Grid<T>` を返します。座標追跡とオフセットも保持します。時間・追加空間は $O(1+H+HW)$ です。返された後に `LazyGrid` を変更しても、その `Grid<T>` には影響しません。
