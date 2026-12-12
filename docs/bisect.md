---
title: bisect
documentation_of: //Algorithm/bisect.hpp
---

## 概要

単調な判定が切り替わる点を求めます。真側・偽側が既知なら `bisect_value`、配列のような半開区間なら `first_true` や `last_true`、実数の誤差を指定するなら `bisect_real_eps` を使います。上限が分からないときは [指数探索](exponential_search.hpp.html) が使えます。

## 使用例

```cpp
#include "Algorithm/bisect.hpp"
#include <cassert>
#include <cmath>

int main() {
    auto small = [](int x) { return x * x <= 50; };
    int ok = 0, ng = 100;
    bisect(ok, ng, small);
    assert(ok == 7 && ng == 8);  // 参照渡し
    static_assert(bisect_value(0, 100, small) == 7);
    auto [a, b] = bisect_bounds(100, 0, [](int x) { return x >= 8; });
    assert(a == 8 && b == 7);

    assert(last_true(0, 100, small) == 7);
    assert(first_false(0, 100, small) == 8);
    assert(!first_false(0, 8, small));  // 8 は区間外
    double x = bisect_real_eps(0., 2., [](double t) { return t * t <= 2; }, 1e-12);
    assert(std::abs(x - std::sqrt(2.)) < 1e-12);
}
```

## 操作早見表

| 呼び出し | 返り値 | 呼び出し元の端点 |
| --- | --- | --- |
| `bisect(ok, ng, f)` | 隣接するまで絞った真側 | 両方を更新 |
| `bisect_value(ok, ng, f)` | 同上 | 変更なし |
| `bisect_bounds(ok, ng, f)` | 最終的な `(ok, ng)` | 変更なし |
| `bisect_real(ok, ng, f, itr = 80)` | 実数の真側 | 両方を更新 |
| `bisect_real_value(ok, ng, f, itr = 80)` | 同上 | 変更なし |
| `bisect_real_eps(ok, ng, f, abs_eps, rel_eps = 0, max_itr = 200)` | 誤差または回数で打ち切った真側 | 変更なし |

`ok` は真側、`ng` は偽側で、大小順は自由です。初期端点は評価しないので、配列外の番兵を置けます。整数では両端が等しいか隣接していれば、そのまま `ok` を返します。

### 半開区間での検索

以下は整数区間 $[l,r)$ だけで `f` を評価し、位置を `std::optional<T>` で返します。空区間や該当なしは `std::nullopt` です。すべて真、すべて偽でも使えます。端点は変更しません。

| 呼び出し | 左から見た判定 | 求める位置 |
| --- | --- | --- |
| `first_true(l, r, f)` | 偽から真 | 最初の真 |
| `last_false(l, r, f)` | 偽から真 | 最後の偽 |
| `first_false(l, r, f)` | 真から偽 | 最初の偽 |
| `last_true(l, r, f)` | 真から偽 | 最後の真 |

## 制約と計算量

- `f` の真偽は高々 1 回切り替わるものとします。整数は `bool` を除く同一の整数型、実数は同一の浮動小数点型を使います。中点は C++20 では `std::midpoint`、C++17 でも端点の差のオーバーフローを避けて計算します。`f` 内の積などは必要に応じて広い型にしてください。
- 初期幅を $D$ とすると、整数の評価回数は $O(1+\log(D+1))$、追加空間は $O(1)$ です。整数版は定数式でも使えます。
- 実数は指定回数以内で、中点が端点と一致すれば終了します。誤差指定時は幅が $\max(\mathrm{abs},\mathrm{rel}\cdot\max(\lvert ok\rvert,\lvert ng\rvert))$ 以下でも終了します。ゼロ付近では絶対誤差も併用してください。回数上限や丸めによって希望の幅まで縮まらないことがあります。
- 半開区間の逆転、非有限の実数端点、負の反復回数、負または非有限の誤差には `std::invalid_argument` を送出します。
