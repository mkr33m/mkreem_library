---
title: 約数・倍数のゼータ変換と GCD・LCM 畳み込み
documentation_of: //Math/divisor_transform.hpp
---

## 概要

正整数を添字に持つ配列について、約数の総和には `divisor_zeta_transform`、倍数の総和には `multiple_zeta_transform` を使います。添字の最大公約数・最小公倍数ごとの積和もまとめて計算できます。添字 0 は使いません。

## 使用例

```cpp
#include "Math/divisor_transform.hpp"
#include <cassert>

int main() {
    using V = std::vector<long long>;
    V f{0, 1, 2, 3, 4};
    osa_k table(4);
    divisor_zeta_transform(f, &table);
    assert(f == V({0, 1, 3, 4, 7}));
    divisor_mobius_transform(f, &table);
    auto g = f;
    multiple_zeta_transform(g);
    assert(g == V({0, 10, 6, 3, 4}));
    assert(gcd_convolution(f, f, &table) == V({0, 55, 20, 9, 16}));
    assert(lcm_convolution(f, f) == V({0, 1, 8, 15, 40}));
}
```

## 操作早見表

`f`、`a`、`b` は長さ $N+1$ の `std::vector<T>` です。どの関数も末尾に `const osa_k* sieve = nullptr` を指定できます。省略すると内部で素数表を構築します。

<div markdown="1" role="region" aria-label="約数・倍数の変換と畳み込み" tabindex="0" style="display: grid; grid-template-columns: minmax(40rem, 1fr); overflow-x: auto;">

| 呼び出し | 計算する値 | 戻り値と副作用 |
| --- | --- | --- |
| `divisor_zeta_transform(f)` | $\sum_{d\mid i} f[d]$ | `void`、`f` を更新 |
| `divisor_mobius_transform(f)` | 約数方向の逆変換 | `void`、`f` を更新 |
| `multiple_zeta_transform(f)` | $\sum_{i\mid j, j\le N} f[j]$ | `void`、`f` を更新 |
| `multiple_mobius_transform(f)` | 倍数方向の逆変換 | `void`、`f` を更新 |
| `gcd_convolution(a, b)` | $\sum_{\gcd(i,j)=k}a[i]b[j]$ | 値渡しで受け取り、新しい配列を返す |
| `lcm_convolution(a, b)` | $\sum_{\operatorname{lcm}(i,j)=k}a[i]b[j]$ | 値渡しで受け取り、新しい配列を返す |

</div>

## 制約と計算量

- $N$ は 0 以上 `INT_MAX` 未満とします。変換は `f[0]` を保持し、畳み込みは入力の添字 0 を無視して結果の添字 0 を 0 にします。空配列同士の畳み込みは空で、空配列の変換は何もしません。
- 畳み込みの入力長が異なると `std::invalid_argument` を送出します。LCM が $N$ を超える組は結果に含めません。
- 加算は可換モノイド、逆変換には可換群の減算、畳み込みには分配法則を満たす乗算と 0 が必要です。変換中の和や点ごとの積まで型に収めます。
- [osa_k](osa_k.hpp.html) を渡す場合は構築時の上限を $N$ 以上にします。小さいと `std::out_of_range` を送出します。ただし配列長が 2 以下（$N=0,1$）のときは素数が不要なので、渡した表の上限に関係なく例外は出ません。配列長 $N+1$ が `INT_MAX` を超えると `std::length_error` を送出します。畳み込みの 3 回の変換では素数一覧を共有します。
- 時間は $O(N\log\log N)$ です。素数表を省略すると、内部で $O(N)$ の表を構築します。渡した場合の単独の変換の追加空間は素数一覧の $O(1+\pi(N))$ です。$\pi(N)$ は $N$ 以下の素数の個数です。畳み込みは引数のコピーを含めて $O(N)$ を使います。

## 原理

素数 $p$ ごとに添字 $i$ と $ip$ を組にします。約数方向は $i$ の昇順、倍数方向は降順に累積して、同じ素数のべきも一度ずつ足します。逆変換はそれぞれ逆順に引きます。GCD は倍数方向、LCM は約数方向に変換し、対応する位置を掛けてから元に戻します。
