---
title: BinomMod
documentation_of: //Math/BinomMod.hpp
---

## 概要

階乗と階乗の逆元を前計算し、二項係数を剰余として求めます。

```cpp
template <typename T>
struct BinomMod;
```

`T` は整数から構築でき、整数または同型との乗算、および `inv()` による逆元計算を提供する剰余型です。法 $m>1$ を固定し、$\gcd(\mathrm{MAX\_N}!,m)=1$ とします。例えば法が素数の場合は $\mathrm{MAX\_N}<m$ です。

## コンストラクタと操作

```cpp
BinomMod() = default;
BinomMod(int MAX_N = 10000000);
T val(int N, int K);
```

`MAX_N` は非負で `MAX_N + 1` が `int` に収まるようにします。階乗の逆元を一回計算して、残りを降順に求めます。時間は $O(\mathrm{MAX\_N}+1)$ と逆元計算一回、空間は $O(\mathrm{MAX\_N}+1)$ です。両コンストラクタに引数なしで適合するため、呼び出しでは上限を明示してください。

`val(N, K)` は $\binom{N}{K}\bmod m$ を表す `T` を返します。$N<0$、$K<0$ または $N<K$ なら `T(0)` を返します。それ以外では $N\le\mathrm{MAX\_N}$ が必要です。剰余の演算を $O(1)$ としてクエリは $O(1)$ 時間です。動的剰余型では構築後に法を変更しないでください。
