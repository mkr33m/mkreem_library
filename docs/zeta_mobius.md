---
title: zeta_mobius
documentation_of: //Math/zeta_mobius.hpp
---

## 概要

ビット集合ごとに、その部分集合の値の総和を `subset_zeta_transform` で一括計算できます。上位集合の総和には `superset_zeta_transform` を使い、対応するメビウス変換で元に戻します。

## 使用例

```cpp
#include "Math/zeta_mobius.hpp"

std::vector<int> f{1, 2, 4, 8};  // 添字は 00, 01, 10, 11。
auto g = f;
subset_zeta_transform(f);        // {1, 3, 5, 15}。部分集合の和。
superset_zeta_transform(g);     // {15, 10, 12, 8}。上位集合の和。
subset_mobius_transform(f);      // {1, 2, 4, 8} に戻る。
```

## 操作早見表

右辺の $F$ は変換前の値です。

| 操作 | 変換後の $F[S]$ |
| --- | --- |
| `subset_zeta_transform` | $\sum_{U\subseteq S}F[U]$ |
| `subset_mobius_transform` | $\sum_{U\subseteq S}(-1)^{\lvert S\setminus U\rvert} F[U]$ |
| `superset_zeta_transform` | $\sum_{U\supseteq S}F[U]$ |
| `superset_mobius_transform` | $\sum_{U\supseteq S}(-1)^{\lvert U\setminus S\rvert} F[U]$ |

## 仕様

```cpp
template <typename T>
void subset_zeta_transform(std::vector<T>& F);
template <typename T>
void subset_mobius_transform(std::vector<T>& F);
template <typename T>
void superset_zeta_transform(std::vector<T>& F);
template <typename T>
void superset_mobius_transform(std::vector<T>& F);
```

ゼータ変換には `+` が可換モノイド上の演算であることを、メビウス変換と逆変換の関係には可換群上の加算と減算であることを要求します。

`F` の長さは $2^n$、$n\ge0$ とし、$2^n$ が正の `int` に収まる必要があります。各ビットについて一回配列を走査するため、時間 $O(1+n2^n)$、追加空間 $O(1)$ です。
