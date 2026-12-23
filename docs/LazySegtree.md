---
title: LazySegtree
documentation_of: //DataStructure/LazySegtree.hpp
---

区間への更新と区間の集計を、どちらも $O(\log N)$ 時間で行う遅延セグメント木です。作用を自分で定義する汎用の木ではなく、競技でよく使う 3 種類があらかじめ用意されています。区間加算・区間代入で和・最小・最大を求める `RangeAddSetSum`、区間に $x\leftarrow ax+b$ を作用させて和を求める `RangeAffineSum`、$0/1$ 列の区間反転・代入で個数・転倒数・最長連続を求める `RangeFlip` です。区間は半開区間 $[l,r)$、添字は $0$ 始まりです。C++17 以降で使えます。GCC / Clang の `__int128` を使います。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 区間加算・区間代入、区間の和・最小・最大 | `RangeAddSetSum<T, Sum>` |
| 区間の加算・代入・乗算（まとめて $x\leftarrow ax+b$）、区間和。mod の計算も可 | `RangeAffineSum<T>` |
| $0/1$ 列の区間反転・区間代入、$1$ の個数・転倒数・最長連続 | `RangeFlip` |
| 区間 chmin / chmax と加算、区間和 | [SegmentTreeBeats](https://mkr33m.github.io/mkreem_library/DataStructure/SegmentTreeBeats.hpp.html) |
| 区間を等差数列で上書き・加算 | [LazySegtree_arith](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree_arith.hpp.html) / [LazySegtree_arith_add](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree_arith_add.hpp.html) |
| 上のどれにも当てはまらない作用 | ACL の `atcoder::lazy_segtree`（作用を自分で定義する） |
| 区間更新がなく、一点更新と区間積だけ | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |

## 3 種類の違い

| | `RangeAddSetSum<T, Sum>` | `RangeAffineSum<T>` | `RangeFlip` |
| --- | --- | --- | --- |
| 要素 | `T`（整数型を想定） | `T`（整数、modint など） | $0$ または $1$ |
| 区間更新 | `add`、`assign` | `apply(a, b)`、`add`、`assign`、`multiply` | `flip`、`assign` |
| 点操作 | `set`、`get` | `set`、`get` | `set`、`get` |
| 区間集計 | `sum`、`min`、`max` | `sum` | `ones`、`inversions`、`longest` |
| 乗算 | なし | あり | なし |
| 最小・最大 | あり | なし | なし |

`RangeAddSetSum` は加算と代入を混ぜて使えますが、乗算はできません。`RangeAffineSum` は乗算を含む作用を扱えますが、乗算で大小関係が変わるので最小・最大は持ちません。3 種類は互いに組み合わせられません。たとえば「区間加算と区間乗算、さらに最大値」のような組み合わせは、ACL の `atcoder::lazy_segtree` で作用を定義します。

## 使用例

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "DataStructure/LazySegtree.hpp"

int main() {
    // 区間加算・区間代入と、和・最小・最大
    std::vector<long long> a = {5, 3, 8, 1, 9};
    RangeAddSetSum<long long> seg(a);
    seg.add(1, 4, 10);      // {5, 13, 18, 11, 9}
    seg.assign(0, 2, 7);    // {7, 7, 18, 11, 9}
    std::cout << seg.sum(0, 5) << ' ' << seg.min(2, 5) << ' ' << seg.max(0, 3) << '\n';  // 52 9 18
    // 左端 0 からの和が 30 以下に収まる最大の右端
    std::cout << seg.max_right(0, [](const auto& x) { return x.sum <= 30; }) << '\n';    // 2

    // 区間の x <- a x + b と、区間和
    RangeAffineSum<long long> aff(std::vector<long long>{1, 2, 3, 4});
    aff.apply(1, 4, 2, 1);  // x <- 2x + 1。{1, 5, 7, 9}
    aff.add(0, 2, 10);      // {11, 15, 7, 9}
    aff.assign(2, 4, 0);    // {11, 15, 0, 0}
    std::cout << aff.sum(0, 4) << ' ' << aff.get(1) << '\n';  // 26 15

    // 0/1 列の区間反転
    std::string s = "1100101";
    RangeFlip bits(s);
    std::cout << bits.longest(0, 7) << '\n';  // 2（連続する 1 の最長）
    bits.flip(2, 5);                          // "1111001"
    std::cout << bits.longest(0, 7) << ' ' << bits.ones(0, 7) << ' '
              << bits.inversions(0, 7) << '\n';  // 4 5 8
}
```

modint で mod の計算をするときは、型 `T` に modint を指定します。ACL を使う場合の、単独でコンパイルできる例です。

```cpp
#include <iostream>
#include <vector>
#include <atcoder/modint>
#include "DataStructure/LazySegtree.hpp"

int main() {
    using mint = atcoder::modint998244353;
    std::vector<mint> a = {1, 2, 3, 4};
    RangeAffineSum<mint> seg(a);
    seg.apply(1, 4, 2, 1);  // [1, 4) の各要素を 2 * x + 1 にする。{1, 5, 7, 9}
    std::cout << seg.sum(0, 4).val() << ' ' << seg.sum(1, 3).val() << '\n';  // 22 12
}
```

## 共通の操作

3 種類とも、次の操作を持ちます。$N$ は `size()` です。`prod`、`max_right`、`min_left` は内部で遅延を伝播するので `const` ではありません。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `size()` / `empty()` | 長さ $N$、$N=0$ かどうか。 | $O(1)$ |
| `prod(l, r)` | $[l,r)$ の集計 `Node` を返す。空区間は何も入っていない `Node{}`。 | $O(\log N)$ |
| `all_prod()` | 全体の集計 `Node`。 | $O(1)$ |
| `max_right(l, f)` | `f(prod(l, r))` が真となる最大の `r`（$l\le r\le N$）。 | $O(\log N)$ |
| `min_left(r, f)` | `f(prod(l, r))` が真となる最小の `l`（$0\le l\le r$）。 | $O(\log N)$ |

`Node` は集計値をまとめた構造体です。`f` は `Node` を受け取る述語で、`f(Node{})` が真で、区間を広げると真から偽へ高々一度だけ変わる（単調な）ものにします。`f(Node{})` は `assert` で検査します。`[k](const auto& x) { return x.len <= k; }`（実行時の変数 `k` を取り込み、$k\ge0$）のような `len` だけを使う述語は、3 種類のどれにも使えます。`x.sum <= K` のように `sum` を使う述語は、`sum` を持つ `RangeAddSetSum` と `RangeAffineSum` で、要素が非負の整数列で `K` も非負のときだけ単調になります（`RangeFlip` の `Node` に `sum` はありません）。

構築は $O(N)$ 時間です。長さは $0\le N\le2^{30}$ で、範囲外（負の数を含む）は `std::length_error` を送出します。区間は $0\le l\le r\le N$、点の添字は $0\le i<N$ で、違反は `assert` で検出されます（`NDEBUG` 下では検査されません）。空区間を渡すと、更新は何もせず、集計は単位元（空の `Node`）を返します。

## RangeAddSetSum

```cpp
template <class T = long long, class Sum = /* 下記 */>
class RangeAddSetSum;
```

| 操作 | 内容 |
| --- | --- |
| `RangeAddSetSum(n, value)` | 長さ `n`、すべて `value`（既定は `T{}`）で作る。`n` の既定は $0$。 |
| `RangeAddSetSum(a)` | `std::vector<T>` の `a` で作る。 |
| `add(l, r, x)` | $[l,r)$ の各要素に `x` を加える。 |
| `assign(l, r, x)` | $[l,r)$ の各要素を `x` にする。 |
| `set(i, x)` / `get(i)` | 一点の代入・取得。 |
| `sum(l, r)` | 和（`Sum`）。 |
| `min(l, r)` / `max(l, r)` | 最小・最大（`T`）。 |

`Node` のメンバは `sum`（`Sum`）、`min`、`max`（`T`）、`len`（長さ、`int`）です。空区間では `sum` が $0$、`min` が `std::numeric_limits<T>::max()`、`max` が `std::numeric_limits<T>::lowest()`、`len` が $0$ になります。`min(l, l)` と `max(l, l)` は上の単位元の値を返すだけなので、空でない区間に対して使ってください。

`Sum` の既定は、`T` が 4 バイト以下の整数なら `long long`、それ以外は `T` 自身です。`T = long long` で和が `long long` に収まらないときは、`RangeAddSetSum<long long, __int128>` のように指定します。各要素の値は `T` に、区間和は `Sum` に収まる前提です。遅延として溜めた加算量は内部で 128 ビット整数に持つので、溜めた加算量の合計が `T` を超えても、各要素の最終的な値が `T` に収まっていれば正しく動きます。

## RangeAffineSum

```cpp
template <class T>
class RangeAffineSum;
```

| 操作 | 内容 |
| --- | --- |
| `RangeAffineSum(n, value)` | 長さ `n`、すべて `value`（既定は `T{}`）で作る。 |
| `RangeAffineSum(a)` | `std::vector<T>` の `a` で作る。 |
| `apply(l, r, a, b)` | $[l,r)$ の各要素 $x$ を $ax+b$ にする。 |
| `add(l, r, x)` | 各要素に `x` を足す。`apply(l, r, 1, x)` と同じ。 |
| `assign(l, r, x)` | 各要素を `x` にする。`apply(l, r, 0, x)` と同じ。 |
| `multiply(l, r, x)` | 各要素に `x` を掛ける。`apply(l, r, x, 0)` と同じ。 |
| `set(i, x)` / `get(i)` | 一点の代入・取得。 |
| `sum(l, r)` | 和（`T`）。空区間は `T{}`。 |

`Node` のメンバは `sum`（`T`）と `len`（`int`）です。作用は行った順に適用されます。`T` には、`+`、`*`、`==`、`T(0)`、`T(1)` と、`int` との積（長さ倍）が使える型を指定します。`atcoder::modint` も使えます。整数型では、作用の適用と合成の積・和を 128 ビット整数で行い、結果を `T` に切り詰めます。区間の和どうしを合わせる `merge` は `T` 同士の加算なので、符号付き整数では区間和や作用の係数などが `T` に収まるようにしてください。素数 mod の計算が目的なら、modint を使ってください。

## RangeFlip

| 操作 | 内容 |
| --- | --- |
| `RangeFlip(n, b)` | 長さ `n`、すべて `b`（$0$ または $1$、既定は $0$）で作る。`n` の既定は $0$。 |
| `RangeFlip(s)` | `'0'` と `'1'` からなる文字列（`std::string_view`、`std::string` など）で作る。 |
| `RangeFlip(a)` | $0$ または $1$ の `std::vector<T>`（`std::vector<bool>` を含む）で作る。 |
| `flip(l, r)` | $[l,r)$ の $0$ と $1$ を入れ替える。 |
| `assign(l, r, b)` | $[l,r)$ をすべて `b` にする。`b` は $0$ か $1$。 |
| `set(i, b)` / `get(i)` | 一点の代入・取得。 |
| `ones(l, r)` | $[l,r)$ にある $1$ の個数。 |
| `inversions(l, r)` | $i<j$ かつ $s_i=1$、$s_j=0$ を満たす組 $(i,j)$ の個数（`long long`）。 |
| `longest(l, r, b)` | $[l,r)$ で `b` が連続する最長の長さ。`b` の既定は $1$。 |

`Node` のメンバは `len`、`ones`、`inversions` と、長さ 2 の配列 `prefix`、`suffix`、`longest` です。配列の添字は値（$0$ か $1$）で、先頭・末尾・内部で、その値が連続する最長の長さを表します。区間を反転すると、転倒数は「$1$ の個数 × $0$ の個数 − 元の転倒数」になります。たとえば `101` の転倒数は $1$ です。`b` や初期値に $0$ と $1$ 以外を渡すと、`assert` で検出されます（`NDEBUG` 下では検査されません）。

## 計算量とメモリ

構築は $O(N)$、`add`、`assign`、`apply`、`flip` などの区間更新と、`prod`、`sum`、`get` などの集計は $O(\log N)$ です。`all_prod` は $O(1)$、`size` と `empty` も $O(1)$ です。木と遅延の配列は、どちらも $O(N)$ です。更新と集計は、区間の両端を通る経路の節点だけで遅延を伝播します。区間が全体のときは根だけを使うので、更新も集計も $O(1)$ です。作用が恒等（`add(l, r, 0)` や `apply(l, r, 1, 0)` など）のときは、何もしません。

## Verify

- `RangeFlip`: AtCoder ABC322 F（`tests/verify/segment_variants/abc322_f.test.cpp`）
- `RangeAffineSum<atcoder::modint998244353>`: Library Checker Range Affine Range Sum（`tests/verify/segment_variants/range_affine_range_sum.test.cpp`）
- 回帰テスト: `tests/segment_variants.cpp`。3 種類を独立した素朴な計算と比較する（`RangeAddSetSum` の Verify はこのテストのみ）。`long long` の極端な値や `short`、`unsigned long long` の確認も含む。
