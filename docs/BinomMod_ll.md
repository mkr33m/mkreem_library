---
title: BinomMod_ll
documentation_of: //Math/BinomMod_ll.hpp
---

## 概要

`long long` の剰余演算で階乗と階乗の逆元を前計算する二項係数の実装です。現行実装のコンストラクタに範囲外アクセスがあり、安全に利用できません。

## コンストラクタと操作

```cpp
BinomModLL(int MAX_N = 10000000, ll MOD = 998244353);
ll val(int N, int K);
```

実装されている計算式は $\binom{N}{K}=N!(K!)^{-1}((N-K)!)^{-1}\pmod{\mathrm{MOD}}$ です。式を用いるには $\mathrm{MAX\_N}\ge0$、$\mathrm{MOD}>1$、$\gcd(\mathrm{MAX\_N}!,\mathrm{MOD})=1$ が必要です。さらに各乗算と拡張ユークリッドの互除法の中間値が `ll` に収まる必要があります。`val` は $N<0$、$K<0$ または $N<K$ で $0$ を返す分岐を持ち、表を読む場合は $N\le\mathrm{MAX\_N}$ を前提としています。

前計算のループは $O(\mathrm{MAX\_N}+1)$ 回の算術演算と逆元計算一回で、表の必要空間は $O(\mathrm{MAX\_N}+1)$ です。照会式は $O(1)$ です。

## 注意点

`factorial` と `factorial_inv` は要素数ゼロで初期化されます。最初の `factorial[0] = 1` が範囲外アクセスになり、コンストラクタを通して有効な階乗表を構築できません。
