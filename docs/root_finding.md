---
title: root_finding
documentation_of: //Math/root_finding.hpp
---

## 概要

閉区間の両端で符号が異なる連続関数の零点には `find_root`、単調関数が目標値に達する最初の位置には `inverse_monotone` を使います。増加・減少のどちらにも対応します。

## 使用例

```cpp
#include "Math/root_finding.hpp"
#include <cassert>
#include <cmath>

int main() {
    auto x = find_root(0., 2., [](double t) { return t * t - 2; });
    assert(x && std::abs(*x - std::sqrt(2.)) < 1e-12);
    auto f = [](double t) { return 10. - 2. * t; };
    auto y = inverse_monotone(0., 5., f, 4.);
    assert(y && std::abs(*y - 3.) < 1e-12);
    assert(!inverse_monotone(0., 5., f, 11.));
}
```

## 操作早見表

| 呼び出し | 返り値 | `std::nullopt` となる場合 |
| --- | --- | --- |
| `find_root(l, r, f)` | 零点 1 個の近似 | 両端で非零かつ同符号 |
| `inverse_monotone(l, r, f, target)` | 目標に到達した側の位置 | 目標が端点の値の範囲外 |

端点は同じ浮動小数点型 `T` で、戻り値は `std::optional<T>` です。端点は変更しません。どちらも末尾に `itr = 100, abs_eps = 0, rel_eps = 0` を指定できます。

## 条件と計算量

- `find_root` は単調性を要求しません。端点が零点ならその場で返します。同符号でも内部に零点が存在する場合があるため、`std::nullopt` は零点がないことの証明にはなりません。
- `inverse_monotone` は広義単調な関数を対象とし、増加なら初めて目標以上、減少なら初めて目標以下になる境界を近似します。平坦部では左端を探します。不連続な場合には目標値と一致しないことがあります。
- $l\le r$ とし、実数端点と目標は有限、誤差は有限かつ非負、反復上限は非負です。違反時は `std::invalid_argument`、非有限の評価値には `std::domain_error` を送出します。
- [実数二分探索](../Algorithm/bisect.hpp.html) と同じ幅の判定または精度限界でも停止します。関数評価は両端を含め最大 $\mathrm{itr}+2$ 回、追加空間は $O(1)$ です。
