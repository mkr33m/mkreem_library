---
title: Binom
documentation_of: //Math/Binom.hpp
---

## 概要

小さい $N$ の二項係数 $\binom{N}{K}$ を、剰余を取らず `long long` で求めます。最大の $N$ を渡して表を作り、`val(n, k)` で答えを取り出します。

## 使用例

```cpp
#include "Math/Binom.hpp"

Binom comb(10);
long long ways = comb.val(5, 2);       // 10
long long impossible = comb.val(3, 4); // 0
```

## 仕様

`ll` は `long long` の別名です。

```cpp
Binom() = default;
Binom(const int& N);
ll val(int i, int j);
```

`Binom(N)` は $0\le i\le N$ の二項係数を構築します。$N\ge0$ とし、全係数が `ll` に収まる必要があります。64 ビット符号付き `ll` では $N\le66$ です。構築の時間・空間は $O((N+1)^2)$ です。

`val(i, j)` は $\binom{i}{j}$ を $O(1)$ 時間で返し、$i<0$、$j<0$ または $i<j$ の場合は $0$ を返します。それ以外のときは $i\le N$ が必要です。デフォルト構築では表が空です。表を参照するクエリの前に `Binom(N)` で初期化した値を用意してください。

## アルゴリズム

パスカルの漸化式 $\binom{i}{j}=\binom{i-1}{j-1}+\binom{i-1}{j}$ で表を埋めます。
