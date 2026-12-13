---
title: BinomMod_ll
documentation_of: //Math/BinomMod_ll.hpp
---

## 整数で法を指定する二項係数

`BinomModLL` の実装は [Binom](https://mkr33m.github.io/mkreem_library/Math/Binom.hpp.html) に集約しました。`Math/BinomMod_ll.hpp` は従来のコード向けの互換ヘッダーです。階乗が可逆でない場合は [BinomAnyMod](https://mkr33m.github.io/mkreem_library/Math/BinomAnyMod.hpp.html) が使えます。

## 使用例

```cpp
#include <cassert>
#include "Math/BinomMod_ll.hpp"

int main() {
    const BinomModLL c(10, 13);
    assert(c.val(8, 3) == 4);  // 56 mod 13
    assert(c(3, 4) == 0);
}
```

`BinomModLL(int n = 0, ll mod = 998244353)` は $n$ までの階乗と逆階乗を構築します。引数なしの場合も必要に応じて自動で拡張するため、初期確保は 0 番目だけです。以前と同じ上限まで事前に構築するには `BinomModLL c(10000000)` とします。

`val(int n, int k)` と `comb(ll n, ll k)` は `long long` の非負の代表元を返し、$k<0$ または $k>n$ なら 0 です。表の上限 $M$ と法 $m>1$ に対し $\gcd(M!,m)=1$ が必要です。構築は $O(M+1+\log m)$ 時間・$O(M+1)$ 空間、構築後の問い合わせは $O(1)$ 時間です。
