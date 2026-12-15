---
title: prime_factorize_map
documentation_of: //Math/prime_factorize_map.hpp
---

## 概要

正整数を素因数分解し、`素数 → 指数` のマップを返します。特定の素因数の指数をキーで参照したいときに使います。

## 使用例

```cpp
#include "Math/prime_factorize_map.hpp"

auto p = prime_factorize_map(60LL);  // 2 → 2、3 → 1、5 → 1。
int twos = p.at(2);                 // 2。60 = 2^2 * 3^1 * 5^1。
```

## 仕様

```cpp
template <typename T>
std::map<T, int> prime_factorize_map(T N);
```

素数をキー、その指数を値とするマップを返します。$N=1$ では空です。`T` は整数型、$N\ge1$ とし（$N=0$ は `{0 → 1}` を返すため不可）、各指数は `int` に収めます。反復条件は残りの値を $N$ として $i\le\lfloor N/i\rfloor$ です。

時間は $O(\sqrt N)$ です。$\omega(N)$ を相異なる素因数の数とするとマップへの挿入は合計 $O(\omega(N)\log(\omega(N)+1))$ で、試し割りの上界に含まれます。出力空間 $O(\omega(N))$、出力以外の追加空間 $O(1)$ です。
