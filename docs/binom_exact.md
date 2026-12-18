---
title: binom_exact
documentation_of: //Math/detail/binom_exact.hpp
---

## 概要

二項係数 $\binom{n}{k}$ を正確な整数として求める内部実装です。[Binom](https://mkr33m.github.io/mkreem_library/Math/Binom.hpp.html) の `binom_exact`、`try_binom_exact` と、[combinatorial_enumeration](https://mkr33m.github.io/mkreem_library/Algorithm/combinatorial_enumeration.hpp.html) の個数・順位の計算が共有しています。ユーザーが直接 include する必要はありません。

直接使うものではないため、次の公開関数を使ってください。

| 用途 | 使う API |
| --- | --- |
| `long long` で 1 回求める。収まらなければ例外 | `binom_exact(n, k)`（`Math/Binom.hpp`） |
| `long long` で 1 回求める。収まらなければ `std::nullopt` | `try_binom_exact(n, k)`（`Math/Binom.hpp`） |
| 型を選んで求める。収まらなければ例外 | `count_combinations<Int>(n, k)`（`Algorithm/combinatorial_enumeration.hpp`） |

内部の `binom_detail::try_exact<Int>(n, k)` は名前空間も含めて非公開です。互換性は保証しません。

## 使用例

```cpp
#include <iostream>
#include "Math/Binom.hpp"
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    std::cout << binom_exact(10, 3) << '\n';
    // 120
    std::cout << binom_exact(1000000, 2) << '\n';
    // 499999500000

    auto x = try_binom_exact(67, 33);
    std::cout << x.has_value() << '\n';
    // 0

    std::cout << count_combinations<unsigned long long>(67, 33) << '\n';
    // 14226520737620288370

    std::cout << count_combinations(3, 5) << '\n';
    // 0
}
```

## 仕様

$k<0$ または $k>n$ のとき値は 0 です。そうでなければ $\binom{n}{k}$ を求め、型 `Int` に収まれば値を、収まらなければ `std::nullopt` を返します。`Int` は 128 ビット以下の整数型です。

`binom_exact` と `count_combinations` は `std::nullopt` を `std::overflow_error` に変えます。`Math/Binom.hpp` の公開仕様は変わりません。

## 制約と計算量

$k$ を $\min(k,n-k)$ に置き換え、$\binom{n}{i}$ を $i=1,\ldots,k$ の順に更新します。途中の値は単調に増えるため、最終値が収まるかを途中で判定できます。

- 64 ビット以下の型は 128 ビットの途中積で割り算をします。
- 128 ビットの型は、掛ける前に最大公約数で約分します。

時間は $O(\min(k,n-k)+1)$、追加空間は $O(1)$ です。

## Verify

このページ専用の Verify はありません。AtCoder の公開サンプルによる Verify は [combinatorial_enumeration](https://mkr33m.github.io/mkreem_library/Algorithm/combinatorial_enumeration.hpp.html) の 5 問で、二項係数の計算そのものは対象外です。
