---
title: 部分集合畳み込み・要素数別ゼータ変換
documentation_of: //Math/subset_convolution.hpp
---

## 概要

集合 $S$ を交わりのない二つの集合に分け、$\sum_{A\subseteq S} a[A]b[S\setminus A]$ を全 $S$ で求めるには `subset_convolution` を使います。重なりを許して和集合だけを指定するときは [OR 畳み込み](bitwise_convolution.hpp.html) を使います。

## 使用例

```cpp
#include "Math/subset_convolution.hpp"
#include <cassert>

int main() {
    using V = std::vector<long long>;
    V a{1, 2, 3, 4}, b{5, 6, 7, 8};
    auto rows = ranked_zeta_transform(a);
    assert(rows[1][3] == 5);  // 01 と 10 の値の和。
    assert(ranked_mobius_transform(rows) == a);
    assert(subset_convolution(a, b) == V({5, 16, 22, 60}));
}
```

## 操作早見表

長さを $N=2^n$ とします。`V` は `std::vector<T>`、`Rows` は `std::vector<V>` です。

<div markdown="1" role="region" aria-label="部分集合畳み込みと要素数別の変換" tabindex="0" style="display: grid; grid-template-columns: minmax(40rem, 1fr); overflow-x: auto;">

| 呼び出し | 戻り値と入力の扱い | 時間 |
| --- | --- | --- |
| `ranked_zeta_transform(f)` | `const V&` を読み、要素数別の部分集合和を `Rows` で返す | $O((n+1)^2N)$ |
| `ranked_mobius_transform(rows)` | `Rows` を値で受け取り、各行の逆変換後に対応する次数を取り出した `V` を返す | $O((n+1)^2N)$ |
| `subset_convolution(a, b)` | 二つの `const V&` を読み、互いに素な分割の積和を `V` で返す | $O((n+1)^2N)$ |

</div>

## 制約・空間計算量

- $n\ge 0$ とし、畳み込む配列は同じ長さにします。行列は $n+1$ 行 $N$ 列です。長さや形状が不正な場合は `std::invalid_argument` を送出します。
- `T` に 0 と加算、逆変換には減算、畳み込みには分配法則を満たす乗算も必要です。整数では要素数別の積和も含めて途中の値が型に収まるようにします。
- 作業空間は出力や引数のコピーを含めて $O((n+1)N)$ です。行列を使い終わる場合は、`ranked_mobius_transform` の引数に `std::move(rows)` を渡すとコピーを省けます。
- 畳み込みは二つの行列と作業用の 1 行を使います。$n=20$、係数が 4 バイトのとき、行列二つだけで 168 MiB です。左側の行列を高次から上書きし、右側の不要な行を解放します。

## 原理

`rows[k][s]` は集合 $s$ に含まれる大きさ $k$ の部分集合の値の和です。各列を多項式とみなして次数 $n$ まで掛け、次数ごとに [メビウス変換](zeta_mobius.hpp.html) を行うと、和集合がちょうど $s$ の項が残ります。そこで次数 $\lvert s\rvert$ を選べば、二つの集合に重複がない項だけを拾えます。`StaticModInt<M>` や `ModInt998244353` など、法がコンパイル時に決まる modint（`Math/detail/modint_traits.hpp` の条件を満たす外部の型を含む）では、法から 64 ビットに収まる積の個数を計算し、まとめて剰余を取ります。
