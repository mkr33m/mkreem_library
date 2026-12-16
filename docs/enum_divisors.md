---
title: enum_divisors
documentation_of: //Math/enum_divisors.hpp
---

## 概要

正整数の正の約数をすべて返します。前計算なしで、単発の整数（64 bit まで）を扱えます。返り値は昇順ではないため、昇順に使う場合はソートします。上限以下の多数の整数には [osa_k](osa_k.hpp.html) も使えます。

## 使用例

```cpp
#include <algorithm>
#include <cassert>
#include <vector>
#include "Math/enum_divisors.hpp"

int main() {
    auto divisors = enum_divisors(12);
    assert(divisors == std::vector<int>({1, 12, 2, 6, 3, 4}));
    std::sort(divisors.begin(), divisors.end());
    assert(divisors == std::vector<int>({1, 2, 3, 4, 6, 12}));

    // 平方根は一度だけ入る
    assert(enum_divisors(36) == std::vector<int>({1, 36, 2, 18, 3, 12, 4, 9, 6}));
    assert(enum_divisors(1) == std::vector<int>({1}));
    assert(enum_divisors(0).empty());

    // 64 bit の合成数も分解して列挙できる
    const long long p = 1000000007, q = 1000000009;
    assert(enum_divisors(p * q) == std::vector<long long>({1, p * q, p, q}));
}
```

## 仕様

```cpp
template<typename T>
std::vector<T> enum_divisors(T N);
```

約数を $d\le\sqrt N$ の小さい順に見て、$d$、続けて $N/d$ を並べた順で返します。同じ値は二度加えません。$N=1$ なら `{1}`、$N\le0$ なら空です。`T` は 64 bit 以下の整数型を想定します。約数は `T` に収まる必要があります。

時間は素因数分解と列挙の和です。素因数分解は [共通実装](detail/factorization.hpp.html) による単発用の高速な方式です。分解後の時間と出力以外の追加空間はどちらも $O(\tau(N))$、出力空間も $O(\tau(N))$ です。$\tau(N)$ は正の約数の個数です。

## アルゴリズム

素因数ごとに、素数冪の昇順列を既存の昇順列に掛けてマージし、全約数の昇順列を作ります。最後にこの列の両端から交互に取り出すと、小さい順の探索と同じ並びになります。素因数分解の計算量と注意点は [素因数分解の共通実装](detail/factorization.hpp.html) を参照してください。
