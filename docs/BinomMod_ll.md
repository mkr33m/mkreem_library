---
title: BinomMod_ll
documentation_of: //Math/BinomMod_ll.hpp
---

## 概要

法を整数で指定し、二項係数の剰余を `long long` で求めます。`val(n, k)` は $0$ 以上、法未満の値を返します。

## 使用例

```cpp
#include "Math/BinomMod_ll.hpp"

BinomModLL comb(10, 13);         // 10! は法 13 で可逆。
long long ways = comb.val(8, 3); // 56 mod 13 == 4
```

## コンストラクタ

```cpp
BinomModLL(int MAX_N = 10000000, ll MOD = 998244353);
```

$0\le\mathrm{MAX\_N}$、$\mathrm{MOD}>1$、$\gcd(\mathrm{MAX\_N}!,\mathrm{MOD})=1$ とします。法が素数なら $\mathrm{MAX\_N}<\mathrm{MOD}$ で満たせます。時間は $O(\mathrm{MAX\_N}+1+\log\mathrm{MOD})$、空間は $O(\mathrm{MAX\_N}+1)$ です。

## 操作

```cpp
ll val(int N, int K);
```

$\binom{N}{K}\bmod\mathrm{MOD}$ の非負の代表値を返します。$N<0$、$K<0$、$N<K$ では $0$ を返します。それ以外では $N\le\mathrm{MAX\_N}$ が必要です。時間・追加空間は $O(1)$ です。`ll` は `long long` の別名です。
