---
title: convex_search
documentation_of: //Algorithm/convex_search.hpp
---

## 概要

整数の半開区間で離散凸関数を最小化し、位置と値を返します。最適な整数の区間全体が必要なら、同じヘッダーから `argmin_range` を使えます。

## 使用例

```cpp
#include "Algorithm/convex_search.hpp"
#include <cassert>
#include <cstdlib>

int main() {
    auto cost = [](int x) { return std::abs(x - 3) + std::abs(x - 7); };
    auto [x, y] = convex_search(0, 10, cost);
    assert(x == 3 && y == 4);
    assert(convex_search(0, 10, cost, SearchTie::Right).first == 7);
    assert(argmin_range(0, 10, cost) == std::make_pair(3, 8));
}
```

## 引数と返り値

`convex_search(l, r, f, tie = SearchTie::Left, comp = std::less<>{})` は $[l,r)$ で最小になる位置と評価値を `std::pair` で返します。`tie` は同値のときの優先側、`comp` は評価値の小さい順を定めます。端点は変更しません。$l\ge r$ には `std::invalid_argument` を送出します。

## 条件と計算量

差分 $f(x+1)-f(x)$ が広義単調増加であれば、隣接する評価値の大小関係が切り替わる点を探せます。内部では [minimize_int](unimodal_search.hpp.html) を使い、差分そのものは計算しません。評価回数は $O(1+\log(r-l))$、追加空間は $O(1)$ です。離散凹関数の最大化には `maximize_int` を使います。
