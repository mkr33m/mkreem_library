---
title: zeta_mobius
documentation_of: //Math/zeta_mobius.hpp
---

## 概要

ビット集合で添字付けされた配列に対し、下位集合または上位集合のゼータ変換と、その逆変換であるメビウス変換をインプレースに施します。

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

| 操作 | 変換後の $F[S]$ |
| --- | --- |
| `subset_zeta_transform` | $\sum_{U\subseteq S}F[U]$ |
| `subset_mobius_transform` | $\sum_{U\subseteq S}(-1)^{\lvert S\setminus U\rvert} F[U]$ |
| `superset_zeta_transform` | $\sum_{U\supseteq S}F[U]$ |
| `superset_mobius_transform` | $\sum_{U\supseteq S}(-1)^{\lvert U\setminus S\rvert} F[U]$ |

右辺の $F$ は変換前の値です。ゼータ変換には `+` が可換モノイド上の演算であることを、メビウス変換と逆変換の関係には可換群上の加算と減算であることを要求します。

`F` の長さは $2^n$、$n\ge0$ とし、$2^n$ が正の `int` に収まる必要があります。各ビットについて一回配列を走査するため、時間 $O(1+n2^n)$、追加空間 $O(1)$ です。`<cassert>` を先に読み込んでください。C++20 の `<bit>` をインクルードします。
