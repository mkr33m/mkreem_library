---
title: RectangleAddSum2D
documentation_of: //DataStructure/RectangleAddSum2D.hpp
---

$H\times W$ の盤面で、矩形への加算（`add`）と矩形の和（`sum`）を、順序を問わず何度でも混ぜて行う二次元 Fenwick 木です。1 マスの代入・取得（`set`・`get`）、左上からの和（`prefix`）、全体の和（`total`）も使えます。値の型 `T` の既定は `long long` で、符号付き整数や modint を指定できます。

矩形は [GridRect](../Others/GridRect.hpp.html) と同じく、`top, bottom, left, right` の順（行の範囲、列の範囲の順）に渡す $0$ 始まりの半開区間 $[top,bottom)\times[left,right)$ です。問題文が $1$ 始まりで端を含む座標のときは、`GridRect::from_1based(top, left, bottom, right)` で変換して渡せます。`RectangleAddSum2D.hpp` を include すれば `GridRect` も使えます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 矩形加算と矩形和が混ざる | `RectangleAddSum2D` |
| 一点更新と矩形和だけ | `RectangleAddSum2D`（`add(i, j, v)`、`set`）、または和を指定した [Segtree2D](Segtree2D.hpp.html) |
| 和以外（最大値・最小値・gcd など）の矩形積、積の境界探索 | [Segtree2D](Segtree2D.hpp.html) |
| 矩形加算を先にすべて行い、あとで各マスの値や矩形和を求める | [Imos2D](Imos2D.hpp.html) |
| 矩形への作用と一点の取得を交互に行う（加算以外の可換な作用も可） | [DualSegtree2D](DualSegtree2D.hpp.html) |
| 更新がなく、矩形和だけ | [PrefixSum2D](PrefixSum2D.hpp.html) |
| 座標が巨大で疎な点の更新と矩形積 | [CompressedSegtree2D](CompressedSegtree2D.hpp.html)、[DynamicSegtree2D](DynamicSegtree2D.hpp.html) |

## 使用例

3 行 4 列の盤面で、矩形和、矩形加算、一点の代入を混ぜます。`GridRect::from_1based` は、$1$ 始まりで右下のマスも含む座標を渡す形です。

```cpp
#include <iostream>

#include "DataStructure/RectangleAddSum2D.hpp"

int main() {
    // 3 行 4 列。マス (i, j) の初期値は 4i + j + 1
    //    1  2  3  4
    //    5  6  7  8
    //    9 10 11 12
    RectangleAddSum2D<> grid(3, 4, [](int i, int j) { return 4 * i + j + 1; });

    std::cout << grid.total() << '\n';                                 // 78
    std::cout << grid.sum(0, 2, 1, 3) << '\n';                         // 18: 行 0..1、列 1..2 → 2 + 3 + 6 + 7
    std::cout << grid.sum(GridRect::from_1based(2, 2, 3, 4)) << '\n';  // 54: 行 1..2、列 1..3

    grid.add(0, 2, 1, 4, 10);  // 行 0..1、列 1..3 の全マスに +10
    //    1 12 13 14
    //    5 16 17 18
    //    9 10 11 12
    std::cout << grid.sum(0, 2, 1, 3) << '\n';  // 58
    std::cout << grid.prefix(2, 2) << '\n';     // 34: 1 + 12 + 5 + 16
    std::cout << grid.get(1, 1) << '\n';        // 16

    grid.set(2, 3, 100);  // マス (2, 3) を 12 から 100 に置き換える
    grid.add(2, 3, -50);  // 同じマスに -50 を加える（100 → 50）
    std::cout << grid.total() << '\n';          // 176: 138 - 12 + 50
}
```

3 引数の `add(i, j, v)` は 1 マスへの加算で、矩形ではありません。`grid.add(0, 2, 5)` はマス $(0,2)$ に $5$ を加えます。

## API 早見表

以下、`T` は値の型、$H$、$W$ は行数、列数で、添字 `i`、`j` は $0$ 始まり、`v` は `T` の値です。

### 構築

| 構築 | 内容 |
| --- | --- |
| `RectangleAddSum2D<T>()` | 空（$0\times0$）の盤面 |
| `RectangleAddSum2D<T>(h, w)` | 全マスが $0$ の $H\times W$ の盤面 |
| `RectangleAddSum2D<T>(h, w, at)` | マス $(i,j)$ の初期値を `T(at(i, j))` にする。`at` は行優先（$i$ の昇順、同じ $i$ では $j$ の昇順）に、各マスで 1 回ずつ呼ぶので、中で標準入力から読める |
| `RectangleAddSum2D<T>(rows)` | `std::vector<std::vector<V>>` の要素を初期値にする。`V` は `T` に変換できる型。全行の幅が等しいこと。`explicit` |

### 操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `add(top, bottom, left, right, v)`、`add(GridRect, v)` | 矩形の全マスに `v` を加える。空の矩形は何もしない | $O(\log(H+1)\log(W+1))$ |
| `add(i, j, v)` | マス $(i,j)$ に `v` を加える | $O(\log(H+1)\log(W+1))$ |
| `set(i, j, v)` | マス $(i,j)$ を `v` にする | $O(\log(H+1)\log(W+1))$ |
| `get(i, j)` | マス $(i,j)$ の値 | $O(\log(H+1)\log(W+1))$ |
| `sum(top, bottom, left, right)`、`sum(GridRect)` | 矩形の和。空の矩形は `T{}` | $O(\log(H+1)\log(W+1))$ |
| `prefix(bottom, right)` | $[0,bottom)\times[0,right)$ の和 | $O(\log(H+1)\log(W+1))$ |
| `total()` | 盤面全体の和 | $O(\log(H+1)\log(W+1))$ |
| `height()`、`width()`、`empty()` | 行数、列数、$H=0$ または $W=0$ か | $O(1)$ |
| `clear()` | 全マスを $0$ に戻す。寸法は変わらない | $O(HW)$ |

`get` も $O(1)$ ではなく、対数の積の時間がかかります。`sum` は、1 マスだけの矩形なら `get` と同じ計算で、それ以外では `prefix` 相当の計算を 4 回行います。

## 制約・計算量

- **寸法**: $H,W\ge0$ の `int` です。$HW$ が `std::vector` の最大要素数を超えると `std::length_error` を送出します。
- **領域**: $HW$ 個の節点を持ち、各節点は 4 つの係数です。係数が 8 バイトなら 1 マスあたり 32 バイトで、$H=W=1000$ なら約 32 MB です。4 バイトなら半分です。
- **範囲**: 矩形（`add(rect, v)` と `sum(rect)`）は $0\le top\le bottom\le H$、$0\le left\le right\le W$ を満たすこと。空の矩形も端点は盤面内に置きます。`prefix(bottom, right)` は $0\le bottom\le H$、$0\le right\le W$ です。1 マスを扱う `add`、`set`、`get` は $0\le i<H$、$0\le j<W$ です。違反は `assert` で検出しますが、`NDEBUG` 下では検査せず、動作は保証されません。
- **空の盤面**: $H=0$ または $W=0$ のとき `empty()` は真で、`total()` と空の矩形の `sum` は `T{}`（$0$）です。
- **時間**: `T` の演算は $O(1)$ とします。構築は $O(HW)$ で、Fenwick 木を線形時間で組み上げます（`at` の呼び出しは含みません）。そのほかは操作表のとおりです。

## 型と桁あふれ

- `T` が整数型（`long long`、`int`、`unsigned`、`short`、`__int128` など）のとき、内部の 4 つの係数と途中の計算は符号なし整数で行います。幅は `T` と同じで、`short` のように `int` より小さい型は `unsigned int`、`__int128` は `unsigned __int128` です。係数は、値に座標を掛けて足し合わせるので `T` の範囲を超えやすいのですが、符号なし整数の演算は $2^N$ を法とするだけで、未定義動作になりません。
- そのため、`get`、`sum`、`prefix`、`total` の答えが `T` に収まっていれば、途中の係数や、加算の途中でマスの値や盤面の和が一時的に `T` を超えていても、正しい値が返ります。答えが `T` に収まらないときの結果は保証されません。符号なしから符号付きへの変換は、C++17 では処理系定義ですが、GCC・Clang は $2^N$ を法とした値にします。
- 整数型以外（modint など）は `T` のまま計算します。`T{}` が $0$ で、`int` から `T(i)` と明示的に変換でき、`+`・`-`・`*` が使える型が対象です。単項の `-` や `+=` は使いません。modint では、答えが法を取った値として求まります。
- `double` などの浮動小数点数は動作を確かめていません。4 つの係数の差を取るので、丸め誤差が大きくなりえます。使わないでください。

## 仕組み

盤面 $a$ の二次元差分 $d$（$a_{ij}=\sum_{x\le i,\,y\le j}d_{xy}$）を考えます。矩形加算は、$d$ の 4 隅への $+v$、$-v$、$-v$、$+v$ の点更新で、盤面の外にある隅は無視します。マスの値 $a_{ij}$ は、$d$ の左上からの和です。矩形 $[0,b)\times[0,r)$ の和は、$d_{xy}$ が $(b-x)(r-y)$ 回数えられるので、

$$\sum_{i=0}^{b-1}\sum_{j=0}^{r-1}a_{ij}=br\sum d_{xy}-r\sum x\,d_{xy}-b\sum y\,d_{xy}+\sum xy\,d_{xy}$$

です。右辺の和はすべて $0\le x<b$、$0\le y<r$ の範囲で、4 つの和（$d$、$x\,d$、$y\,d$、$xy\,d$）を、それぞれ Fenwick 木で求めれば計算できます。この実装は 4 つをまとめて 1 本の木にし、各節点が 4 つの係数を持ちます。矩形加算の 4 隅の更新は、更新経路が重なる部分を 1 回の走査にまとめます。矩形 $[top,bottom)\times[left,right)$ の和は、$P(bottom,right)-P(top,right)-P(bottom,left)+P(top,left)$ です。ここで $P$ は `prefix` です。

## Verify

- `tests/rectangle_add_sum2d.cpp`: `long long` と、小さい法で折り返す自作の型で、空の盤面や 2 冪でない寸法を含む多数の寸法を全探索と比べます。`LLONG_MAX` と `LLONG_MIN` を含む盤面（総和は $-3$）や `short` も確かめます。
- `tests/verify/segtree2d/tessoku_book_h.test.cpp`: AtCoder tessoku-book H。盤面をコンストラクタのコールバックで標準入力から読み、`GridRect::from_1based(a, b, c, d)` で矩形和を答えます。
