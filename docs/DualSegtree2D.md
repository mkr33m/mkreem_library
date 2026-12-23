---
title: DualSegtree2D
documentation_of: //DataStructure/DualSegtree2D.hpp
---

盤面の長方形全体に値を作用させ、マス 1 つの現在値を取り出す二次元セグ木です。[Segtree2D](Segtree2D.hpp.html)（一点更新・長方形の積）と更新・取得の役割が逆なので、双対と呼びます。`apply` で長方形に作用させ、`get` で現在値を調べます。作用は可換モノイドの演算 `op` で合成するため、加算のほかに最小値・最大値・排他的論理和なども使えます。逆元を使わずに値を置き換える `set` と、全マスを一度に取り出す `materialize()` もあります。C++17 以降で使えます。

## 選び分け

| やりたいこと | 使うもの |
| --- | --- |
| 長方形への作用（最小値の更新・反転など、加算以外も可）と、マス 1 つの値の取得を交互に行う | `DualSegtree2D` |
| 更新をすべて終えてから、全マスの値を一度に知りたい | `DualSegtree2D` の `materialize()`。加算のように逆元がある演算なら [Imos2D](Imos2D.hpp.html) のほうが軽い |
| 長方形への加算と、長方形の和 | [RectangleAddSum2D](RectangleAddSum2D.hpp.html)（`get` で一点取得もできる） |
| 一点更新と、長方形の積（和・最小値など） | [Segtree2D](Segtree2D.hpp.html) |
| 座標が大きく疎な、一点更新と長方形の積 | [CompressedSegtree2D](CompressedSegtree2D.hpp.html)（更新する点を先読みできる）、[DynamicSegtree2D](DynamicSegtree2D.hpp.html)（先読みできない） |

`DualSegtree2D` は $H$ 行 $W$ 列の盤面全体を持つので、メモリは約 $4HW$ 個の `S` です。座標が大きくても、更新する長方形を先に読めるなら、端点を座標圧縮した盤面で使えます（この型に圧縮の機能はありません）。

## 使用例

3 行 4 列の盤面に加算を重ねて、値を取り出します。長方形は [GridRect](../Others/GridRect.hpp.html) と同じ `top, bottom, left, right` の順に、行の範囲、列の範囲を $0$ 始まりの半開区間 $[top,bottom)\times[left,right)$ で渡します。引数が 3 つの `apply(i, j, v)` は 1 マスだけへの作用です。`GridRect` は `DualSegtree2D.hpp` が読み込むので、別に include する必要はありません。

```cpp
#include <iostream>
#include <vector>

#include "DataStructure/DualSegtree2D.hpp"

int add(int a, int b) { return a + b; }
int zero() { return 0; }

int main() {
    DualSegtree2D<int, add, zero> grid(3, 4);  // 3 行 4 列。全マス 0

    grid.apply(0, 2, 1, 4, 5);            // 行 0..1、列 1..3 に +5（top, bottom, left, right）
    grid.apply(GridRect{1, 3, 1, 3}, 2);  // 行 1..2、列 1..2 に +2
    grid.apply(2, 0, 7);                  // マス (2, 0) だけに +7
    // ここまでの盤面
    //   0 5 5 5
    //   0 7 7 5
    //   7 2 2 0

    std::cout << grid.get(1, 1) << '\n';  // 7
    std::cout << grid(2, 3) << '\n';      // 0

    grid.set(1, 1, 100);                  // マス (1, 1) を 100 に置き換える。ほかのマスは変わらない
    std::cout << grid.get(1, 1) << '\n';  // 100
    std::cout << grid.get(1, 2) << '\n';  // 7

    // 全マスを一度に取り出す。grid は変わらない
    const std::vector<std::vector<int>> cells = grid.materialize();
    std::cout << cells.size() << ' ' << cells[0].size() << '\n';  // 3 4
    std::cout << cells[1][1] << ' ' << cells[2][0] << '\n';       // 100 7
    // cells は { {0, 5, 5, 5}, {0, 100, 7, 5}, {7, 2, 2, 0} }
}
```

`op` と `e` は関数として渡します。C++17 ではラムダを渡せないので、通常の関数を定義します。`S`、`op`、`e` を次のように変えると、加算以外の作用になります。

| 作用 | `S` | `op(a, b)` の中身 | `e()` の戻り値 |
| --- | --- | --- | --- |
| 長方形への加算 | `int`、`long long` など | `a + b` | `0` |
| 長方形での最小値の更新 | `int` など | `std::min(a, b)` | `INT_MAX` |
| 長方形の反転（排他的論理和） | `bool` | `a != b` | `false` |

最大値の更新なら、`std::max(a, b)` と十分小さい値（`INT_MIN` など）を使います。

## API 早見表

`DualSegtree2D<S, op, e>` の `S` は値の型、`op` は `S` を 2 つ受け取って `S` を返す関数、`e` は単位元を返す引数なしの関数です。盤面は $H$ 行 $W$ 列で、マス $(i,j)$ の現在値を $a_{i,j}$ と書きます。`rect` は `GridRect` です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `DualSegtree2D()` | $0\times0$ の空の盤面 | $O(1)$ |
| `DualSegtree2D(h, w)` | $H$ 行 $W$ 列で、全マスが `e()` | $O(1+HW)$ |
| `DualSegtree2D(h, w, cell)` | $a_{i,j}$ の初期値を `cell(i, j)` の戻り値（`S` に変換）にする。`cell` は行優先で各マスにつきちょうど 1 回呼ばれる | $O(1+HW)$ |
| `DualSegtree2D(rows, map)` | 初期値を `map(rows[i][j])` にする。`rows` は `std::vector<Row>`（`Row` は `std::vector<T>` や `std::string` など）で、全行の長さが等しい。`rows` が空なら $0\times0$ | $O(1+H+HW)$ |
| `DualSegtree2D(rows)` | `std::vector<std::vector<T>>` の各要素を `S` に変換して初期値にする | $O(1+H+HW)$ |
| `height()`、`width()`、`empty()` | $H$、$W$、$H=0$ または $W=0$ か | $O(1)$ |
| `apply(top, bottom, left, right, v)`、`apply(rect, v)` | 長方形 $[top,bottom)\times[left,right)$ の全マスで $a_{i,j}\leftarrow\mathrm{op}(a_{i,j},v)$ | $O(\log(H+1)\log(W+1))$ |
| `apply(i, j, v)` | マス $(i,j)$ だけで $a_{i,j}\leftarrow\mathrm{op}(a_{i,j},v)$ | $O(1)$ |
| `get(i, j)`、`operator()(i, j)` | $a_{i,j}$ を返す | $O(\log(H+1)\log(W+1))$ |
| `set(i, j, v)` | $a_{i,j}\leftarrow v$。ほかのマスは変わらない。逆元は使わない | $O(\log(H+1)\log(W+1))$ |
| `materialize()` | 全マスの値を `std::vector<std::vector<S>>`（$H$ 行 $W$ 列）で返す。盤面は変わらない | $O(1+H+HW)$ |
| `clear()` | 全マスを `e()` に戻す。初期値も消え、寸法は変わらない | $O(1+HW)$ |

## 制約・計算量

- `op` は結合的かつ可換な二項演算、`e()` はその単位元で、どちらも副作用のない関数にします。`op(a, b)` と `op(b, a)` が異なる演算（後から作用した値で置き換える、文字列の連結、行列の積など）は扱えません。
- マスの添字は $0\le i<H$、$0\le j<W$、長方形は $0\le top\le bottom\le H$、$0\le left\le right\le W$ です。空の長方形（`top == bottom` または `left == right`）は何もしませんが、この範囲には収める必要があります。盤面からはみ出しうる長方形は、`GridRect` の `clipped(h, w)` で切り詰めてから渡します。違反は `assert` で検出しますが、`NDEBUG` を定義すると検査されず、動作は保証されません。
- $H$、$W$ は `int` の非負値です。負の値や、領域の大きさが表せないほど大きい値は `std::length_error` です。
- メモリは、$H,W\ge1$ のとき $(2H-1)(2W-1)+1$ 個の `S`、$H=0$ または $W=0$ のとき $0$ 個です。$H=W=1000$ の `int` なら約 $4\times10^6$ 個で、16 MB ほどです。
- オーバーフローは呼び出し側の責任です。値の大きさと作用の回数に合わせて `S` を選びます（加算なら `long long` など）。

時間は API 早見表のとおりで、`op`、`e`、`cell`、`map` の呼び出しは 1 回 $O(1)$ として数えています。`apply` は、行区間が $O(\log H)$ 個、列区間が $O(\log W)$ 個のノードに分かれ、その組すべてに `op` を 1 回ずつ呼びます。全幅または 1 列の長方形は列方向のノードが 1 個、全高または 1 行の長方形は行方向のノードが 1 個なので、それぞれ $O(\log(H+1))$、$O(\log(W+1))$ で済みます。全マスを `get` で順に調べると $O(HW\log(H+1)\log(W+1))$ になるので、全マスが必要なら `materialize()` を使います。`materialize()` は、返す配列を除いて $O(1+\log(H+1))$ 個の `S` の作業領域で動きます。出力の $H$ 行の確保が先に要るので、$W=0$ の空の盤面でも時間は $O(1+H)$ かかります。

## 注意点

- 5 引数の `apply(top, bottom, left, right, v)` は、行の範囲、列の範囲の順で、`bottom` と `right` は含みません。$1$ 始まりで端を含む座標で与えられる問題では `GridRect::from_1based(top, left, bottom, right)` を渡します。$0$ 始まりで端を含む座標なら `bottom + 1`、`right + 1` を渡します。3 引数の `apply(i, j, v)` は 1 マスだけへの作用で、長方形ではありません。
- `apply(i, j, v)` は現在値に `op` で合成し、`set(i, j, v)` は値を `v` に置き換えます。最小値の更新では、`apply` で値を大きくすることはできませんが、`set` なら元の値によらず `v` にできます。
- `materialize()` が返す配列は、呼んだ時点の写しです。以後の更新は反映されず、呼ぶたびに全マスを計算します。更新と交互に全マスが必要になる使い方には向きません。
- `clear()` は、`cell` や `rows` で与えた初期値も含めて、全マスを `e()` に戻します。
- `detail/Segtree2DBase.hpp` は、長方形を木のノードに分ける処理などを `Segtree2D` と共有する内部専用のヘッダーです。直接 include せず、`DualSegtree2D.hpp` だけを include します。

## 仕組み

行方向の木の各ノードが、列方向の同じ形の木を 1 本ずつ持つ二段の構成です。どちらの木も葉を $[n,2n)$ に並べた木で、$n$ は $2$ の冪でなくてもかまいません。行ノード $u$ と列ノード $v$ の組には、$u$ の行と $v$ の列の全マスへまとめて作用した値の合成が入ります。

- `apply` は、行区間を $O(\log H)$ 個、列区間を $O(\log W)$ 個のノードに分け、すべての組の値に `v` を `op` で合成します。押し下げ（遅延伝播）はしません。
- `get(i, j)` は、行 $i$ の葉から根までの各行ノードと、列 $j$ の葉から根までの各列ノードの、すべての組の値を `op` で合成します。可換なので、合成の順序は結果に影響しません。
- `set(i, j, v)` は、マス $(i,j)$ を含むノードの値を葉まで押し下げて、このマスだけに効く作用を残さないようにします。経路上のノードに入っている作用は、根から順に手元で `op` により累積し、経路に含まれない兄弟ノードにだけ渡して、経路上のノードは `e()` に戻します。対象マスの旧作用は葉に書き戻す必要がないので捨て、対象以外のマスの値は保たれます。最後に対象の葉の組を `v` で置き換えると、このマスだけが `v` になります。逆元は要りません。
- `materialize()` は、行の木を根から深さ優先でたどります。根から現在の行ノードまでの値を列方向のノードごとに合成した配列を、1 本の経路ぶんだけ作業領域に持ちます。列方向のノードは最大 2048 個ずつのブロックに分け、ブロックごとに行の木をたどり直すので、作業領域は $W$ によらず $O(1+\log(H+1))$ 個で済みます。葉の行では、列方向の木の内部ノードの中間値を、出力のその行のまだ確定していない位置に置き、葉の値で順に上書きして、その行のマスの値を並べます。葉 $W+j$ の親は $j$ 以上の位置にあるので、中間値は読み出す前に上書きされません。盤面の木は変わりません。

## テスト

- `tests/dual_segtree2d.cpp`: $H$ が $0$ から $32$、$W$ が $0$ から $23$ までの代表的な寸法（空の盤面を含む）で、加算と最小値の長方形への作用、一点への作用、`set`、`clear` を愚直な二次元配列と比べます。`bool` の反転、既定構築も等値比較もできず単位元が $0$ でない型、`std::string` の行からの構築、極端な寸法の空の盤面も確認します。奇数長を含む寸法で、`set` した 1 マス以外の値が変わらないことと、`materialize()` を続けて呼んでも結果が変わらないことを調べます。$W=1025$ や $2049$ など、`materialize()` の列ブロック（2048 個）の区切りをまたぐ幅も試します。
- Verify: AtCoder 競プロ典型 90 問の typical90_ab（`tests/verify/segtree2d/typical90_ab.test.cpp`）。$1000\times1000$ の盤面に $N$ 個の長方形を `apply` で重ね、`materialize()` で全マスの重なりを数えて、ちょうど $k$ 個に覆われたマスの数を $k=1,\ldots,N$ について出力します。x 座標を行、y 座標を列として渡します。
