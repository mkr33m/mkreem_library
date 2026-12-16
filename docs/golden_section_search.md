---
title: golden_section_search
documentation_of: //Algorithm/golden_section_search.hpp
---

## 概要

実数の閉区間で単峰関数を最小化します。評価が重いときに適し、最初の 2 点を評価した後、区間を 1 回縮めるごとに内点の新規評価は最大 1 回です。最大化には `golden_section_search<false>` を使います。

## 使用例

```cpp
#include "Algorithm/golden_section_search.hpp"
#include <cassert>
#include <cmath>

int main() {
    int calls = 0;
    auto [x, y] = golden_section_search(0.L, 100.L, [&](long double t) {
        ++calls;
        return (t - 37) * (t - 37) + 5;
    }, 100, 1e-12L);
    assert(std::abs(x - 37) < 1e-7L && std::abs(y - 5) < 1e-12L);
    assert(calls <= 75);
}
```

## 引数と返り値

`golden_section_search(l, r, f, itr = 100, abs_eps = 0, rel_eps = 0, tie = SearchTie::Left, comp = std::less<>{})` は、$[l,r]$ 内の近似点とその評価値を `std::pair` で返します。端点は変更しません。

- `f` は連続で最適区間の外で狭義単調とします。`comp` は評価値の小さい順、`tie` は同値な候補の優先側です。`SearchTie::Right` で右を優先します。丸めがあるため実数の最適区間の端を厳密に求める用途には使えません。
- $l>r$、非有限の端点、負の `itr`、負または非有限の誤差は `std::invalid_argument`、非有限の評価値は `std::domain_error` です。$l=r$ なら 1 回だけ評価して返します。
- 反復上限、[絶対・相対誤差による幅の判定](detail/unimodal.hpp.html)、または内点の精度限界で終了します。最後に残った評価済みの点、両端、中点を比較するため、境界での最適値も候補になります。

## 計算量と仕組み

黄金比を $\varphi=(1+\sqrt{5})/2$ とすると、丸めを無視した各反復後の幅は直前の $1/\varphi$ 倍です。$1-1/\varphi=1/\varphi^2$ なので、片方の内点が次の区間の内点に重なります。反復が $k$ 回なら最終候補を含めて評価は最大 $k+4$ 回、追加空間は $O(1)$ です。
