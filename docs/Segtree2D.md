---
title: Segtree2D
documentation_of: //DataStructure/Segtree2D.hpp
---

$H\times W$ の盤面で、1 マスの値を更新しながら矩形の積（和、最大値、最小値、gcd、xor など）を求める二次元セグメント木です。演算は結合的かつ可換なもの（可換モノイド）に限ります。矩形の積が条件を満たす限り矩形を上下左右へ広げる境界探索（`max_right`・`min_left`・`max_bottom`・`min_top`）もできます。

矩形は [GridRect](../Others/GridRect.hpp.html) と同じく、`top, bottom, left, right` の順（行の範囲、列の範囲の順）に渡す $0$ 始まりの半開区間 $[top,bottom)\times[left,right)$ です。`Segtree2D.hpp` を include すれば `GridRect` も使えます。一次元の列なら [Segtree](Segtree.hpp.html)、更新が矩形加算ばかりなら次の表の [Imos2D](Imos2D.hpp.html) や [RectangleAddSum2D](RectangleAddSum2D.hpp.html) が向きます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 大きさが固定の盤面で、一点更新と矩形の積（和以外も） | `Segtree2D` |
| 積が条件を満たす限界まで、矩形を上下左右に広げる | `Segtree2D` の境界探索 |
| 矩形加算と矩形和 | [RectangleAddSum2D](RectangleAddSum2D.hpp.html) |
| 更新がなく、矩形和だけ | [PrefixSum2D](PrefixSum2D.hpp.html) |
| 矩形加算をすべて行ってから、各マスの値をまとめて知る（密な盤面） | [Imos2D](Imos2D.hpp.html) |
| 座標が巨大で疎。更新する点を先に登録できる | [CompressedSegtree2D](CompressedSegtree2D.hpp.html) |
| 座標が巨大で疎。更新する点を先読みできない | [DynamicSegtree2D](DynamicSegtree2D.hpp.html) |
| 矩形への可換な作用と、一点の取得 | [DualSegtree2D](DualSegtree2D.hpp.html) |

疎な座標を扱う `CompressedSegtree2D` と `DynamicSegtree2D` は、矩形を `xl, xr, yl, yr`（$x$ の範囲が先）の半開区間で渡します。

### 密な盤面と疎な点集合

| | `Segtree2D` | `CompressedSegtree2D` | `DynamicSegtree2D` |
| --- | --- | --- | --- |
| 盤面 | 密（$H\times W$ の全マスを持つ） | 疎（登録した点だけ） | 疎（更新した点だけ） |
| 更新する場所 | 盤面内のどこでも | 構築時に登録した点（オフライン） | 事前の登録は不要（オンライン） |
| 座標の大きさ | $H$、$W$ に比例してメモリを使う（約 $4HW$ 個の値） | 大きくてよい。座標圧縮は内部で行う | 大きくてよい（$10^9$、$10^{18}$ など） |
| 境界探索 | 上下左右の 4 方向 | $x$ 方向のみ | なし |
| 演算 | 可換モノイド | 可換モノイド | 可換モノイド |

矩形の積に `op` の逆元が要らないのは、3 つとも共通です。求めるのが和だけで、盤面が密なら、一点更新も矩形加算も [RectangleAddSum2D](RectangleAddSum2D.hpp.html) で扱えます。

## 使用例

数字の盤面で最大値を管理する例です。`op` と `e` は関数をテンプレート引数に渡します（C++17 ではラムダを直接渡せません）。境界探索の述語は、関数を `max_right<under7>(...)` のようにテンプレート引数で渡す形と、ラムダを引数で渡す形のどちらも使えます。

```cpp
#include <algorithm>
#include <climits>
#include <iostream>
#include <string>
#include <vector>

#include "DataStructure/Segtree2D.hpp"

int maximum(int a, int b) { return std::max(a, b); }
int lowest() { return INT_MIN; }
bool under7(int s) { return s < 7; }  // 最大値が 7 未満なら真。広げるほど最大値は増えるので単調

int main() {
    // 3 行 4 列。各マスの値は数字 1 文字
    //   3 1 4 1
    //   5 9 2 6
    //   5 3 5 8
    const std::vector<std::string> rows = {"3141", "5926", "5358"};
    Segtree2D<int, maximum, lowest> seg(rows, [](char c) { return c - '0'; });

    std::cout << seg.prod(0, 2, 1, 3) << '\n';            // 9: 行 0..1、列 1..2
    std::cout << seg.prod(GridRect{1, 3, 2, 4}) << '\n';  // 8: 行 1..2、列 2..3
    std::cout << seg.prefix(1, 4) << '\n';                // 4: 行 0 の全体
    std::cout << seg.all_prod() << '\n';                  // 9

    // 行 0..1 を固定し、列 0 から右へ広げる。列 0 は最大 5、列 1 まで足すと 9
    std::cout << seg.max_right<under7>(0, 2, 0) << '\n';  // 1: 列 [0, 1) まで真
    // 行 0..1 を固定し、列 2 から左へ広げる。列 2 は最大 4、列 1 まで足すと 9
    std::cout << seg.min_left<under7>(0, 2, 3) << '\n';   // 2: 列 [2, 3) まで真
    // 列 2..3 を固定し、行 0 から下へ広げる。行 1 までは最大 6、行 2 まで足すと 8
    std::cout << seg.max_bottom(0, 2, 4, [](int s) { return s < 7; }) << '\n';  // 2: 行 [0, 2) まで真
    // 列 0 を固定し、行 2 から上へ広げる。行 0 まで足しても最大 5
    std::cout << seg.min_top<under7>(3, 0, 1) << '\n';    // 0: 行 [0, 3) まで真

    seg.set(1, 1, 0);                           // (1, 1) の 9 を 0 に置き換える（値を下げられる）
    std::cout << seg.prod(0, 2, 1, 3) << '\n';  // 4: {1, 4, 0, 2} の最大値
    seg.add(2, 0, 7);                           // (2, 0) を op(5, 7) = 7 にする
    std::cout << seg.get(2, 0) << '\n';         // 7
}
```

## API 早見表

以下、`Segtree2D` は `Segtree2D<S, op, e>` の略です。`S` は値の型、$H$、$W$ は行数、列数で、添字 `i`、`j` は $0$ 始まり、`x` は `S` の値です。

### 構築

| 構築 | 内容 |
| --- | --- |
| `Segtree2D()` | 空（$0\times0$）の盤面 |
| `Segtree2D(h, w)` | 全マスが `e()` の $H\times W$ の盤面 |
| `Segtree2D(h, w, cell)` | マス $(i,j)$ の値を `cell(i, j)`（`S` に変換）にする。行優先（$i$ の昇順、同じ $i$ では $j$ の昇順）に、各マスで 1 回ずつ呼ぶ |
| `Segtree2D(rows)` | `std::vector<std::vector<T>>` の要素を値にする。全行の幅が等しいこと。`explicit` |
| `Segtree2D(rows, map)` | `rows[i][j]` を `map` で変換した値にする。`std::vector<std::string>` の文字盤はこの形 |
| `Segtree2D(grid)`、`Segtree2D(grid, map)` | `grid.height()`、`grid.width()`、`grid(i, j)` を持つ型から作る。[Grid](../String/Grid.hpp.html) や別の `Segtree2D` を渡せる。1 引数版は `explicit` |
| `Segtree2D::read(h, w, in)` | `in`（省略時は `std::cin`）から `S` を $HW$ 個、行優先で読む。`static` 関数。標準入力は [Input](../Others/Input.hpp.html) の設定に連動し、`INPUT_FASTIO` なら Input 経由で読む（整数などは直接、`double` などは同じバッファから 1 語を取り出して `operator>>` で変換）。通常版や他のストリームを渡したときは従来どおり `operator>>` |

### 操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `get(i, j)`、`operator()(i, j)` | マス $(i,j)$ の値 | $O(1)$ |
| `set(i, j, x)` | マス $(i,j)$ を `x` に置き換える。最大値などで値を下げたいときもこちら | $O(\log(H+1)\log(W+1))$ |
| `add(i, j, x)` | マス $(i,j)$ を `op(現在値, x)` にする。和なら加算、最大値なら `x` との大きいほう | $O(\log(H+1)\log(W+1))$ |
| `prod(top, bottom, left, right)`、`prod(GridRect)` | 矩形の積。空の矩形は `e()` | $O(\log(H+1)\log(W+1))$ |
| `row_prod(i, left, right)` | 行 `i` の列 $[left,right)$ の積 | $O(\log(W+1))$ |
| `col_prod(j, top, bottom)` | 列 `j` の行 $[top,bottom)$ の積 | $O(\log(H+1))$ |
| `prefix(bottom, right)` | `prod(0, bottom, 0, right)` | $O(\log(H+1)\log(W+1))$ |
| `all_prod()` | 盤面全体の積。空の盤面では `e()` | $O(1)$ |
| `max_right`、`min_left`、`max_bottom`、`min_top` | 境界探索（次の節） | $O(\log(H+1)\log(W+1))$ |
| `height()`、`width()`、`empty()` | 行数、列数、$H=0$ または $W=0$ か | $O(1)$ |
| `clear()` | 全マスを `e()` に戻す。寸法は変わらない | $O(HW)$ |

### 境界探索

`f` は `S` を受け取って `bool` を返す関数で、矩形の積が条件を満たすかを判定します。行（または列）の範囲を固定し、起点から 1 列（または 1 行）ずつ矩形を広げていったとき、`f` が真でいられる限界の端を返します。`f` に渡るのは、固定した範囲と起点からの範囲でできる矩形全体の積です。4 つとも、`f` を引数で渡す形 `max_right(top, bottom, left, f)` と、関数を `max_right<f>(top, bottom, left)` のようにテンプレート引数で渡す形があります。

| 操作 | 固定する範囲 | 広げる向き | 戻り値 |
| --- | --- | --- | --- |
| `max_right(top, bottom, left, f)` | 行 $[top,bottom)$ | 列 `left` から右へ | `f(prod(top, bottom, left, r))` が真になる最大の `r`（$left\le r\le W$） |
| `min_left(top, bottom, right, f)` | 行 $[top,bottom)$ | 列 `right - 1` から左へ | `f(prod(top, bottom, l, right))` が真になる最小の `l`（$0\le l\le right$） |
| `max_bottom(top, left, right, f)` | 列 $[left,right)$ | 行 `top` から下へ | `f(prod(top, b, left, right))` が真になる最大の `b`（$top\le b\le H$） |
| `min_top(bottom, left, right, f)` | 列 $[left,right)$ | 行 `bottom - 1` から上へ | `f(prod(t, bottom, left, right))` が真になる最小の `t`（$0\le t\le bottom$） |

- `f(e())` は真にします（`assert` で検査します）。
- 広げるにつれて、`f` は真から偽へ高々 1 回だけ変わるものにします。偽になったあとに真へ戻ってはいけません。最大値なら `s < K`、最小値なら `s >= K`、非負の値の和なら `s <= K` のような形です。`f` は副作用のない関数にします。
- 戻り値は矩形の端そのものです。`max_right` と `max_bottom` の戻り値は含まない端、`min_left` と `min_top` の戻り値は含む端で、そのまま `prod` の引数に使えます。たとえば `prod(top, bottom, left, max_right(top, bottom, left, f))` が、条件を満たす最大の矩形の積です。
- 最初の 1 列（`max_bottom`・`min_top` なら 1 行）を加えた時点で偽なら、起点そのもの（`left`、`right`、`top`、`bottom`）を返します。最後まで真なら盤面の端（`W`、`0`、`H`、`0`）を返します。固定する範囲が空（`top == bottom` や `left == right`）のときは積が常に `e()` なので、これも盤面の端を返します。

## 制約・計算量

- **演算**: `op` は結合的かつ可換、`e()` は単位元とします。`op` と `e` は副作用のない関数で、渡し方は [Segtree](Segtree.hpp.html) と同じです。積を取る順序は決まっておらず、一次元の `Segtree` と違って非可換な演算は使えません。
- **寸法と領域**: $H,W\ge0$ の `int` です。負の値や、$4HW$ が `std::size_t` に収まらない値は `std::length_error` を送出します。確保する `S` は、$H,W\ge1$ なら $(2H-1)(2W-1)+1$ 個（約 $4HW$ 個）、$H=0$ または $W=0$ なら $0$ 個です。$H$、$W$ を 2 冪に切り上げないので、2 冪でない寸法でも領域は約 $4HW$ 個です。`S` が 8 バイトで $H=W=1000$ なら約 32 MB です。
- **範囲**: 添字は $0\le i<H$、$0\le j<W$ です。矩形は $0\le top\le bottom\le H$、$0\le left\le right\le W$ を満たし、空の矩形も端点は盤面内に置きます。境界探索で固定する行（または列）の範囲も同じ条件を満たすこと。起点は盤面の端を含めて盤面内に置きます（`max_right` の `left` なら $0\le left\le W$）。違反は `assert` で検出しますが、`NDEBUG` 下では検査せず、動作は保証されません。
- **空の盤面**: $H=0$ または $W=0$ のとき `empty()` は真で、`all_prod()` と空の矩形の `prod` は `e()` です。`height()` と `width()` は、指定した値のままです。
- **`S`**: コピーでき、`op` と `e` の戻り値が `S` に変換できる型にします。`read` は `S x{}` に `operator>>` で読みます（標準入力で `INPUT_FASTIO` のときは [Input](../Others/Input.hpp.html) 経由で、整数などは直接、`double` などは同じバッファから 1 語を取り出して `operator>>` で変換するため、`FastIO` が直接扱えない型も読めます。通常版や他のストリームでは従来どおり `operator>>` です）。`S` の演算のオーバーフローは呼び出し側の責任です。和なら `long long` などの広い型を選びます。
- **時間**: `op`、`f`、`S` のコピーは $O(1)$ とします。構築は $O(HW)$ です。`prod` は行区間を $O(\log(H+1))$ 個、列区間を $O(\log(W+1))$ 個の節点に分け、組み合わせた分だけ `op` を呼びます。1 行や 1 列だけの矩形、全行や全列にまたがる矩形は、片方の次元の分解だけで済みます。境界探索で `f` を呼ぶ回数は、探索する向きの長さを $n$（`max_right`・`min_left` なら $W$、`max_bottom`・`min_top` なら $H$）として $O(\log(n+1))$ 回です。

## 仕組み

行方向の木の各節点が、列方向の木（長さ $2W-1$）を 1 本ずつ持ちます。行の節点 $x$ の列の節点 $y$ には、$x$ の部分木に含まれる行と、$y$ の部分木に含まれる列のマスの積が入ります。どちらの方向も、葉を $[n,2n)$ に詰めて節点 $k$ の子を $2k$、$2k+1$ とする非再帰の木で、$n$ を 2 冪に切り上げません。$n$ が 2 冪でないと、節点が配列の端をまたいで飛び飛びの要素を持つことがあるので、可換性が必要です。

更新は、行の葉から根までの各行節点で、列方向の葉から根までを更新します。`prod` は行区間と列区間をそれぞれ節点に分解し、すべての組の積を合成します。列の分解は全行の節点で共有し、1 回だけ求めます。この分解と領域の大きさの計算は `DataStructure/detail/Segtree2DBase.hpp` にあり、[CompressedSegtree2D](CompressedSegtree2D.hpp.html) と [DualSegtree2D](DualSegtree2D.hpp.html) も同じヘッダーを include します。内部専用なので、直接 include せず `Segtree2D.hpp` を使ってください。

## Verify

- `tests/segtree2d.cpp`: 総和と最大値で、空の盤面や 2 冪でない寸法を含む多数の寸法を全探索と比べます。`set`、`add`、`get`、`prod`、`row_prod`、`col_prod`、`prefix`、`all_prod`、`clear`、4 方向の境界探索を対象にし、文字盤、行列、`read`、別の `Segtree2D` からの構築も使います。同じファイルで `CompressedSegtree2D` も検査します。
- `tests/unified_io.cpp`: 標準入力の `read` が Input の設定に連動することと、他のストリームを渡した `read` が従来どおりであることを確認します。
- `tests/verify/segtree2d/abc228_f.test.cpp`: AtCoder ABC228 F。$c\times d$ の窓の和を `PrefixSum2D` で求めて、最大値の `Segtree2D`（`op` は最大値、`e` は $0$）に載せ、各 $a\times b$ の窓の内側の最大値を `prod` で求めます。
- `tests/bench/segtree2d.cpp`: 2 冪に切り上げる通常の反復型との実行時間の比較用プログラムです。
