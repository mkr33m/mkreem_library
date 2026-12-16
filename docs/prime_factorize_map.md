---
title: prime_factorize_map
documentation_of: //Math/prime_factorize_map.hpp
---

## 概要

正整数を素因数分解し、`素数 → 指数` のマップを返します。特定の素因数の指数をキーで参照したいときに使います。前計算なしで、単発の整数を 64 bit まで高速に分解できます。上限以下の多数の整数には [osa_k](osa_k.hpp.html) も使えます。

## 使用例

```cpp
#include <cassert>
#include <map>
#include "Math/prime_factorize_map.hpp"

int main() {
    auto p = prime_factorize_map(60LL);  // 2 → 2、3 → 1、5 → 1。
    int twos = p.at(2);                  // 2。60 = 2^2 * 3^1 * 5^1。
    assert(twos == 2 && p.size() == 3 && p.count(7) == 0);
    assert(prime_factorize_map(1).empty());

    // 64 bit の合成数
    const long long a = 1000000007, b = 1000000009;
    const auto q = prime_factorize_map(a * b);
    assert(q.size() == 2 && q.at(a) == 1 && q.at(b) == 1);
}
```

## 仕様

```cpp
template <typename T>
std::map<T, int> prime_factorize_map(T N);
```

素数をキー、その指数を値とするマップを返します。$N=1$ では空です。`T` は整数型、$N\ge1$ とします。非正値は対象外で、実装は `{N → 1}` を返しますが、この挙動に依存しないでください。各指数は `int` に収まります。

分解は [prime_factorize_vector](prime_factorize_vector.hpp.html) と同じ方式で、$N\le2^{64}-1$ を高速に処理します。素数判定は確定的ですが、因子探索の時間は入力と乱数に依存し、最悪時間は保証しません。64 bit を超える型は値が 64 bit に収まるまで試し割りで、高速化の対象外です。詳細は [素因数分解の共通実装](detail/factorization.hpp.html) を参照してください。

素数の昇順に末尾ヒント付きで挿入するため、挿入は 1 個あたり償却 $O(1)$ です。出力空間 $O(\omega(N))$ です。出力以外の追加空間は、64 bit 以下の型では $O(1)$ です。64 bit より幅の広い型では、素因数の組を一時的に vector に保持するため $O(1+\omega(N))$ です。$\omega(N)$ は相異なる素因数の数です。
