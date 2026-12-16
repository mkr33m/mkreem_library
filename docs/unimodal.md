---
title: 単峰関数探索の共通仕様
documentation_of: //Algorithm/detail/unimodal.hpp
---

## 概要

[整数・実数の最適化](../unimodal_search.hpp.html)、[三分探索](../ternary_search.hpp.html)、[黄金分割探索](../golden_section_search.hpp.html)、[フィボナッチ探索](../fibonacci_search.hpp.html) の同値処理と評価値の比較を共通化しています。利用時は各探索のヘッダーをインクルードしてください。

## 使用例

```cpp
#include "Algorithm/unimodal_search.hpp"
#include <cassert>

int main() {
    struct Cost { int error; };
    auto cost = [](int x) { return Cost{(x - 3) * (x - 4)}; };
    auto less = [](Cost a, Cost b) { return a.error < b.error; };
    auto [x, y] = minimize_int(0, 9, cost, SearchTie::Right, less);
    assert(x == 4 && y.error == 0);
}
```

## 同値処理と制約

- `comp(a, b)` は評価値に狭義弱順序を定めます。両方向とも偽なら同値です。既定の `SearchTie::Left` は左の候補、`SearchTie::Right` は右の候補を優先します。最大化では比較の向きだけを反転します。
- 最小化では最適区間の手前で狭義減少、後ろで狭義増加とします。最大化では逆にします。整数の最適区間は 1 点でも全域でも構いません。実数では連続性も仮定し、丸めによる見かけ上の同値があるため位置は近似です。
- 実数は現在の端点を $l,r$ とし、幅が $\max(\mathrm{abs},\mathrm{rel}\cdot\max(\lvert l\rvert,\lvert r\rvert))$ 以下になるか、反復上限や浮動小数点の精度限界に達すると終了します。誤差は位置の区間幅に対する指定です。評価値の誤差上限は保証しません。
- 整数の半開区間 API の空区間 ($l\ge r$)、実数の逆順 ($l>r$)、非有限な実数端点、負の反復上限、負または非有限の誤差は `std::invalid_argument`、浮動小数点の評価値が非有限なら `std::domain_error` です。従来の整数閉区間 `ternary_search` では $l>r$ のみ `std::invalid_argument` で、$l=r$ は有効です。実数でも $l=r$ は有効で、その点だけを評価して返します。共通処理は各比較につき $O(1)$ 回の比較関数呼び出しと $O(1)$ の追加空間を使います。
