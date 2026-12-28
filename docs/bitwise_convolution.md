---
title: ビット演算の畳み込み・Walsh–Hadamard 変換
documentation_of: //Math/bitwise_convolution.hpp
---

## 概要

添字を OR・AND・XOR した結果ごとに、積 $a[i]b[j]$ の総和を求めます。同じ配列を何回も畳み込む場合は `_pow` で終わる関数を使います。XOR の変換結果だけを使いたい場合は `walsh_hadamard_transform` を選びます。

## 使用例

```cpp
#include "Math/bitwise_convolution.hpp"
#include <cassert>

int main() {
    using V = std::vector<long long>;
    V a{1, 2, 3, 4}, b{5, 6, 7, 8};
    assert(or_convolution(a, b) == V({5, 28, 43, 184}));
    assert(and_convolution(a, b) == V({103, 52, 73, 32}));
    assert(xor_convolution(a, b) == V({70, 68, 62, 60}));
    assert(and_convolution_pow(a, 0) == V({0, 0, 0, 1}));
    assert(xor_convolution_pow(a, 2) == xor_convolution(a, a));
    walsh_hadamard_transform(a);
    assert(a == V({10, -2, -4, 0}));
    inverse_walsh_hadamard_transform(a);
    assert(a == V({1, 2, 3, 4}));
}
```

## 操作早見表

$a,b$ は同じ長さ $N=2^n$ の `std::vector<T>`、`k` は非負の `long long` です。畳み込みは引数を値で受け取り、新しい `std::vector<T>` を返します。

<div markdown="1" role="region" aria-label="ビット演算の畳み込みと累乗" tabindex="0" style="display: grid; grid-template-columns: minmax(40rem, 1fr); overflow-x: auto;">

| 関数 | 計算内容 | 0 乗で 1 になる添字 |
| --- | --- | --- |
| `or_convolution(a, b)` / `or_convolution_pow(a, k)` | $i\cup j=S$ の対を集計 | $0$ |
| `and_convolution(a, b)` / `and_convolution_pow(a, k)` | $i\cap j=S$ の対を集計 | $N-1$ |
| `xor_convolution(a, b)` / `xor_convolution_pow(a, k)` | $i\oplus j=S$ の対を集計 | $0$ |

</div>

<div markdown="1" role="region" aria-label="Walsh–Hadamard 変換" tabindex="0" style="display: grid; grid-template-columns: minmax(40rem, 1fr); overflow-x: auto;">

| 変換 | 更新内容 | 戻り値 |
| --- | --- | --- |
| `walsh_hadamard_transform(f)` | $f[S]$ を $\sum_U(-1)^{\lvert S\cap U\rvert}f[U]$ に更新 | `void` |
| `inverse_walsh_hadamard_transform(f)` | `f` を逆変換して上書き | `void` |

</div>

## 制約・計算量

- 空配列、2 のべきでない長さ、長さの不一致、負の指数では `std::invalid_argument` を送出します。長さ 1 も扱えます。
- 係数には加減乗算を持つ可換環を使います。累乗には 0 と 1 も必要です。変換途中や点ごとの積・累乗も型に収めます。
- 剰余の型には、自前の `StaticModInt<M>`（`ModInt998244353` など）、`DynamicModInt<Id>`（`ModInt`）のほか、`Math/detail/modint_traits.hpp` が検出する演算がそろう外部の modint（ACL の `static_modint` を含む）も使えます。法が定数の型だけが専用の経路の対象です。
- XOR の逆変換では 2 で割ります。体などでは $N$ が可逆であることが必要です。法が定数で偶数の modint（`StaticModInt<M>` や ACL の `static_modint` など）では、長さ 2 以上の逆変換に `std::domain_error` を送出します。
- 符号付き整数では各段で和と差を 2 で割ります。割り切れないときは `std::domain_error` を送出し、配列は途中まで更新される場合があります。符号なし整数での逆変換は `static_assert` によりコンパイルエラーになるため、`xor_convolution` と `xor_convolution_pow` も使えません。OR・AND の畳み込みと順変換は使えます。
- 変換と通常の畳み込みは時間 $O(1+nN)$、累乗は $O(N(1+n+\log(k+1)))$ です。変換の追加空間は $O(1)$、畳み込みと累乗の作業空間は引数のコピーを含めて $O(N)$ です。

## 高速化と入力の渡し方

`and_convolution` と `or_convolution` は、次の条件をすべて満たすとき専用の処理を使います。公開 API、必要な代数的性質、計算量、例外は変わりません。

- 要素型が法の定数な modint（`ModInt998244353`、`ModInt1000000007`、同じ法の `StaticModInt<M>`、必要な演算がそろう外部の `static_modint`）で、`sizeof(T) == 4`（4 バイト）であり、法が $998244353$ または $1000000007$ です。`DynamicModInt<Id>` は対象外です。外部の法の定数な型でサイズが 4 バイトでないものは専用処理の対象外ですが、汎用処理で同じ結果が得られます。
- 長さが $64$ 以上で、x86-64 の GCC / Clang 上の AVX2 環境です。
- マクロ `MKREEM_ZETA_PORTABLE` が定義されていません。定義すると、この専用処理は無効になります。

このとき上位ビットを先に処理し、最大 4096 要素ずつ順変換、点ごとの積、逆変換を行います。条件を満たさない場合や XOR、累乗には、この専用処理はありません。変換の内部処理は [ゼータ変換・メビウス変換](zeta_mobius.hpp.html) も参照してください。

畳み込みは引数を値で受け取ります。呼び出し後に入力が不要なら `std::move` で渡すと、コピーを避けられます。

```cpp
auto c = and_convolution(std::move(a), std::move(b));  // a, b は以後使わない
```

動作確認には `tests/zeta_mobius.cpp`、`tests/verify/zeta/bitwise_and_convolution.test.cpp`、`tests/verify/zeta/or_via_and.test.cpp` があります。

## 原理

OR は部分集合方向、AND は上位集合方向の [ゼータ変換](zeta_mobius.hpp.html) で点ごとの積に移ります。XOR は和と差を取る Walsh–Hadamard 変換で同様に処理します。累乗は一度変換し、各要素を二分累乗してから逆変換します。
