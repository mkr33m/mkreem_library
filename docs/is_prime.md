---
title: is_prime
documentation_of: //Math/is_prime.hpp
---

## 概要

エラトステネスのふるいで $0$ から $N$ までの素数判定と素数一覧を前計算します。

```cpp
IsPrime(int N);
bool is_prime(int x);
const std::vector<int>& get_primes() const&;
```

`IsPrime(N)` では $N\ge1$ とします。$N+1$、ループ条件の `i*i` とふるい内の `j+i` が `int` に収まる範囲が必要です。構築時間 $O(N\log\log(N+2))$、空間 $O(N)$ です。

`is_prime(x)` は $0\le x\le N$ のとき素数かを返します。`get_primes()` は素数の昇順配列への読み取り専用参照を返します。参照の使用中はインスタンスを保持してください。どちらも $O(1)$ 時間です。
