---
title: PrefixSum2D
documentation_of: //DataStructure/PrefixSum2D.hpp
---

二次元累積和です。「固定した盤面について、長方形領域の和を多数求めたい」場合に使います。構築後の各クエリは $O(1)$ です。

## 使い分け

| 求めたいこと | 使うもの |
| --- | --- |
| 固定した盤面の長方形和を多数 | `PrefixSum2D` |
| 長方形への加算を多数した後の各マスの値 | `Imos2D` |
| 値の更新とクエリが交互に混ざる | 更新に対応していないため不向き（再構築が必要） |

## 使用例

```cpp
#include "DataStructure/PrefixSum2D.hpp"

// 1 2 3
// 4 5 6
PrefixSum2D<long long> sums(2, 3, [](int i, int j) { return 3 * i + j + 1; });
auto part = sums.sum(0, 2, 1, 3);   // 行 0..1、列 1..2: 2 + 3 + 5 + 6 = 16
auto row1 = sums.sum(1, 2, 0, 3);   // 4 + 5 + 6 = 15
auto none = sums.sum(1, 1, 0, 3);   // 空長方形: 0

std::vector<std::vector<int>> data{ {1, 2}, {3, 4} };
PrefixSum2D<long long> from_rows(data);
auto all = from_rows.sum(0, 2, 0, 2);  // 10
```

## API

| 操作 | 内容 |
| --- | --- |
| `PrefixSum2D<T>(h,w,cell)` | $H\times W$ の盤面を `cell(i,j)` の値から構築。各値は `T` に変換される。 |
| `PrefixSum2D<T>(rows)` | 長方形の二次元ベクトルから構築。全行の幅が等しいことが前提。`T` を省略するとベクトルの要素型になる。 |
| `sum(top,bottom,left,right)` / `sum(GridRect)` | 半開長方形 $[top,bottom)\times[left,right)$ の和。 |
| `height()` / `width()` | 入力の寸法。 |

## 注意点

- 構築時にだけ値を読みます。構築後に元の配列を変更しても反映されません。更新が必要なら作り直します。
- 区間は半開で、盤面内に収めます。範囲外や `top > bottom` は `assert` で検出されますが、`NDEBUG` 下では検査されず、動作は保証されません。空長方形の和は `T{}` です。
- `T{}` を加法の単位元として使い、加算と減算ができる型を指定します。内部の累積和 `prefix_` と `sum` の途中計算（差や和）も `T` で行うため、これらの途中の値まで表せる型にしてください。符号付き整数では、途中計算も含めて範囲内に収まる必要があります（オーバーフローは未定義動作）。元の要素型が `int` でも、和が大きくなる場合は `T` に `long long` を指定してください（`rows` 版は `PrefixSum2D<long long>(rows)` のように書けます）。
- `Imos2D::build()` の結果を渡すと、加算後の盤面の長方形和を求められます。

## 計算量

構築は時間・空間 $O((H+1)(W+1))$、`sum` は $O(1)$ です。
