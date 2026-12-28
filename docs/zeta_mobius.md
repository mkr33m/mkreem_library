---
title: zeta_mobius
documentation_of: //Math/zeta_mobius.hpp
---

## 概要

すべてのビット集合 $S$ について、部分集合の値の総和を一括で求めるには `subset_zeta_transform`、上位集合の総和には `superset_zeta_transform` を使います。元に戻すには、同じ方向の `mobius` を使います。最大値・最小値なども第 2 引数で指定できます。

## 使用例

```cpp
#include "Math/zeta_mobius.hpp"
#include <cassert>

int main() {
    std::vector<int> f{1, 2, 4, 8};  // 添字は 00, 01, 10, 11。
    auto g = f;
    subset_zeta_transform(f);
    superset_zeta_transform(g);
    assert(f == std::vector<int>({1, 3, 5, 15}));
    assert(g == std::vector<int>({15, 10, 12, 8}));
    subset_mobius_transform(f);
    superset_mobius_transform(g);
    assert(f == g && f[3] == 8);

    std::vector<int> best{3, 1, 4, 2};
    subset_zeta_transform(best, [](int x, int y) { return std::max(x, y); });
    assert(best == std::vector<int>({3, 3, 4, 4}));
}
```

## 操作早見表

どの関数も `std::vector<T>& f` を上書きし、戻り値は `void` です。右辺の $f$ は変換前の配列です。

<div markdown="1" role="region" aria-label="ゼータ変換とメビウス変換" tabindex="0" style="display: grid; grid-template-columns: minmax(40rem, 1fr); overflow-x: auto;">

| 呼び出し | 既定の変換後の値 $f[S]$ | 省略可能な第 2 引数 |
| --- | --- | --- |
| `subset_zeta_transform(f)` | $\sum_{U\subseteq S}f[U]$ | 加算に相当する二項演算 |
| `subset_mobius_transform(f)` | $\sum_{U\subseteq S}(-1)^{\lvert S\setminus U\rvert} f[U]$ | 減算に相当する二項演算 |
| `superset_zeta_transform(f)` | $\sum_{U\supseteq S}f[U]$ | 加算に相当する二項演算 |
| `superset_mobius_transform(f)` | $\sum_{U\supseteq S}(-1)^{\lvert U\setminus S\rvert} f[U]$ | 減算に相当する二項演算 |

</div>

## 制約と計算量

- 長さは $N=2^n$、$n\ge 0$ です。長さ 1 は変化せず、空配列や 2 のべきでない長さでは `std::invalid_argument` を送出します。
- 既定の演算は `+` と `-` です。指定する二項演算は `op(更新先, 参照元)` で呼び、結果を更新先に代入します。ゼータ変換には可換モノイド、逆変換には可換群とその減算を使います。
- 最大値・最小値・GCD・ビット OR・AND は集約に使えますが、一般には復元できません。XOR は同じ演算で復元できます。`Others/Ops.hpp` の `XorAndOps<int>::add` と `XorAndOps<int>::sub` も指定できます。
- 中間値まで型に収めます。例えば `{-1, 0, INT_MAX, 1}` の部分集合和はすべて `int` に収まりますが、途中で `INT_MAX + 1` が現れるので `long long` などが必要です。
- 時間は $O(1+n2^n)$、追加空間は $O(1)$ です。各段で添字の 1 ビットだけが異なる対をまとめて処理し、全体で $n2^n/2$ 回更新します。

## 高速化と関連操作

第 2 引数を省略した 1 引数呼び出しでは、x86-64 の GCC / Clang で、長さ 64 以上の 32・64 ビット整数、および自前の [`StaticModInt<M>`](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) など、`Math/detail/modint_traits.hpp` の条件を満たす 32 ビットの固定法の型（ACL の `static_modint` を含む）に対し、実行時に AVX2 の有無を判定します。AVX2 が使えるときは、下位ビットを 16 KiB ごとのブロックで処理し、更新しない側にゼロを入れるシフトと複数段の融合で高速化します。それ以外の型・長さ・環境では汎用版を使い、下位ビットを最大 32 KiB のブロックで処理します。第 2 引数に演算を指定した場合は、型や長さによらず汎用版です。公開 API、要件、計算量、例外は変わりません。

`MKREEM_ZETA_PORTABLE` を全翻訳単位で定義すると明示的な AVX2 実装を無効にできます。

ベンチマークと再現方法は [zeta_mobius の測定](https://github.com/mkr33m/mkreem_library/blob/main/benchmarks/zeta_mobius.md) と [mobius の測定](https://github.com/mkr33m/mkreem_library/blob/main/benchmarks/mobius.md) にあります。mobius の測定は変換単体に加え、AND 畳み込み（順変換 2 回、点ごとの積、逆変換）も対象です。どちらも入出力は時間に含めません。ジャッジでの実時間は、入出力、型、コンパイル条件によって異なり、同じ比にはなりません。

- 集合の和・積・対称差による畳み込みには [ビット演算の畳み込み](bitwise_convolution.hpp.html) を使います。
- 要素数別の和や互いに素な分割には [部分集合畳み込み](subset_convolution.hpp.html) を使います。
- 整数の約数・倍数についての和には [整除関係の変換](divisor_transform.hpp.html) を使います。
