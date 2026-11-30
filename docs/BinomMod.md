---
title: BinomMod
documentation_of: //Math/BinomMod.hpp
---

## 概要

二項係数を `atcoder::modint` などの剰余型で求めます。問い合わせで使う $N$ の上限を指定し、`val(n, k)` でその剰余型の答えを得ます。

## 使用例

```cpp
#include <atcoder/modint>
#include "Math/BinomMod.hpp"

using mint = atcoder::modint998244353;
BinomMod<mint> comb(100);
mint ways = comb.val(10, 3);  // 120 mod 998244353
int answer = ways.val();     // 120
```

## 仕様

```cpp
template <typename T>
struct BinomMod;
```

`T` は整数から構築でき、整数または同型との乗算、および `inv()` による逆元計算を提供する剰余型です。法 $m>1$ を固定し、$\gcd(\mathrm{MAX\_N}!,m)=1$ とします。例えば法が素数の場合は $\mathrm{MAX\_N}<m$ です。

## コンストラクタと操作

```cpp
BinomMod() = default;
BinomMod(int MAX_N);
T val(int N, int K);
```

`MAX_N` は非負とします。階乗の逆元を一回計算して、残りを降順に求めます。時間は $O(\mathrm{MAX\_N}+1)$ と逆元計算一回、空間は $O(\mathrm{MAX\_N}+1)$ です。デフォルト構築では表は空です。有効な範囲を問い合わせる前に、上限を指定して構築した値を使ってください。

`val(N, K)` は $\binom{N}{K}\bmod m$ を表す `T` を返します。$N<0$、$K<0$ または $N<K$ なら `T(0)` を返します。それ以外では $N\le\mathrm{MAX\_N}$ が必要です。剰余の演算を $O(1)$ としてクエリは $O(1)$ 時間です。動的剰余型では構築後に法を変更しないでください。

## アルゴリズム

階乗と階乗の逆元を使って $\binom{N}{K}=N!/(K!(N-K)!)$ を剰余で求めます。
