---
title: BinomMod
documentation_of: //Math/BinomMod.hpp
---

## 剰余型での二項係数

`BinomMod<T>` の実装は [Binom](https://mkr33m.github.io/mkreem_library/Math/Binom.hpp.html) に集約しました。`Math/BinomMod.hpp` は従来のコード向けの互換ヘッダーです。新しいコードでは `Math/Binom.hpp` からも同じ型を使えます。

## 使用例

```cpp
#include <cassert>
#include <atcoder/modint>
#include "Math/BinomMod.hpp"

int main() {
    using mint = atcoder::modint998244353;
    const BinomMod<mint> c(100);
    assert(c.val(10, 3).val() == 120);
    assert(c(5, 2) == 10 && c.perm(5, 2) == 20);
}
```

`BinomMod<T> c(n)` は $n$ までの階乗・逆階乗を構築します。既定の上限は 0 で、必要に応じて自動で拡張します。`val(int n, int k)` と `comb(ll n, ll k)` は `T` を返し、$k<0$ または $k>n$ なら 0 です。表の上限 $M$ と法 $m>1$ に対し $\gcd(M!,m)=1$ が必要です。構築は $O(M+1)$ 時間と逆元計算 1 回、空間 $O(M+1)$、構築後の問い合わせは $O(1)$ 時間です。動的な法は構築前に設定して固定します。
