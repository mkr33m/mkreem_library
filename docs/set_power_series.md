---
title: 集合べき級数の積・逆元・指数・対数
documentation_of: //Math/set_power_series.hpp
---

## 概要

ビット集合に係数を持たせ、互いに素な集合の和集合を積として扱います。集合分割の重みの総和を求めるときは `set_power_series_exp`、分割全体の値から 1 ブロックの重みを復元するときは `set_power_series_log` を使います。

## 使用例

```cpp
#include "Math/set_power_series.hpp"
#include <cassert>

int main() {
    using V = std::vector<long long>;
    V f{0, 2, 3, 4};
    auto g = set_power_series_exp(f);
    assert(g == V({1, 2, 3, 10}));  // 2 要素をまとめると 4、分けると 2 × 3。
    assert(set_power_series_log(g) == f);
    V a{1, 2, 3, 4};
    auto inv = set_power_series_inv(a);
    assert(inv == V({1, -2, -3, 8}));
    assert(set_power_series_mul(a, inv) == V({1, 0, 0, 0}));
}
```

## 操作早見表

`V` は長さ $N=2^n$ の `std::vector<T>` です。引数は `const V&` で受け取り、すべて新しい `V` を返します。入力は変化しません。

<div markdown="1" role="region" aria-label="集合べき級数の演算" tabindex="0" style="display: grid; grid-template-columns: minmax(40rem, 1fr); overflow-x: auto;">

| 呼び出し | 戻り値 | 定数項の条件 |
| --- | --- | --- |
| `set_power_series_mul(f, g)` | [部分集合畳み込み](subset_convolution.hpp.html) による積 | なし |
| `set_power_series_inv(f)` | 積が空集合で 1、ほかで 0 になる乗法逆元 | `f[0]` が可逆 |
| `set_power_series_exp(f)` | 各集合を空でないブロックに分割し、各ブロックの係数を掛けた値の総和 | `f[0] == 0` |
| `set_power_series_log(f)` | 指数を取ると `f` に戻る級数 | `f[0] == 1` |

</div>

## 制約と計算量

- $n\ge 0$ とし、二つの配列の長さはそろえます。空配列や長さの違反には `std::invalid_argument`、指数・対数の定数項の違反には `std::domain_error` を送出します。
- 係数には単位元を持つ可換環を使い、`==`・`!=` による比較も必要です。指数・対数では整数による除算が不要で、法 2 でも計算できます。途中の積や和のオーバーフローに注意します。
- 逆元では定数項の逆数が必要です。符号付き整数は $\pm1$、符号なし整数は 1 に対応します。整数や固定法 modint（自前の `StaticModInt<M>`、`Math/detail/modint_traits.hpp` の条件を満たす外部型。外部 ACL の `static_modint` も含む）でこの条件を満たさないときは `std::domain_error` を送出します。固定法 modint では、値が 0 のほか、法と互いに素でない値も不可です。ほかの型は `T(1) / f[0]` で正しい逆数を得られることが必要です。
- いずれも時間 $O((n+1)^2N)$、追加空間 $O((n+1)N)$ です。指数・対数・逆元は、長さ 1 から始めて 2 倍ずつ処理するので、最大の部分集合畳み込みは長さ $N/2$ です。$N=1$ ($n=0$) では部分集合畳み込みを一度も呼ばず、定数項だけで結果が決まります。

## 原理

新しい要素を表す変数を $x$ として、含まない部分と含む部分に $f=a+xb$ と分けます。$x^2=0$ なので次の式が成り立ちます。

- 指数は $\exp(a+xb)=\exp(a)+xb\exp(a)$ です。
- 逆元は $(a+xb)^{-1}=a^{-1}-xba^{-2}$ です。
- 対数は $\log(a+xb)=\log(a)+xba^{-1}$ です。

上半分の係数を下半分の計算結果から求め、対数では次の段で使う逆元も同時に更新します。
