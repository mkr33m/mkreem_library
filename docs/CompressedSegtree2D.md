---
title: CompressedSegtree2D
documentation_of: //DataStructure/CompressedSegtree2D.hpp
---

座標が大きい（疎な）平面で、一点更新と矩形の積取得を行う二次元セグメント木です。更新する点は構築時に登録します。登録した点への `set`（代入）と `add`（`op` による合成）、半開区間 $[xl,xr)\times[yl,yr)$ にある点の積 `prod` は、どちらも $O(\log(N+1)\log(X+1))$ 時間です。$N$ は登録した点の個数、$X$ は異なる $x$ 座標の個数です。座標圧縮は内部で行うので、問題の座標をそのまま渡せます。メモリは座標の大きさによらず $O(N\log(X+1))$ で、`op` に逆元は要りません（`max` や `gcd` なども使えます）。$x$ 方向の境界探索 `max_right_x` / `min_left_x` もあります。C++17 以降で使えます。

## 選び分け

| 状況 | 使うもの |
| --- | --- |
| 盤面が小さく、全マスを添字 $(i,j)$ で持てる | [Segtree2D](Segtree2D.hpp.html) |
| 座標が大きく疎で、更新される点を先に列挙できる（クエリを先読みできる） | `CompressedSegtree2D`（このページ） |
| 座標が大きく、更新される点を先読みできない | [DynamicSegtree2D](DynamicSegtree2D.hpp.html) |
| 矩形全体への作用と、一点の値の取得 | [DualSegtree2D](DualSegtree2D.hpp.html) |
| 矩形への加算と、矩形の和 | [RectangleAddSum2D](RectangleAddSum2D.hpp.html) |

## 使用例

座標は `int`、値は `long long` の和を使う例です。コメントは各呼び出しの戻り値です。

```cpp
#include <tuple>
#include <utility>
#include <vector>

#include "DataStructure/CompressedSegtree2D.hpp"

long long sum(long long a, long long b) { return a + b; }
long long zero() { return 0; }
bool le14(long long s) { return s <= 14; }

int main() {
    using Tree = CompressedSegtree2D<long long, sum, zero, int>;  // 値は long long、座標は int
    using Item = std::tuple<int, int, long long>;                 // (x, y, 初期値)

    // 更新し得る点を初期値つきで登録する。(7, 5) は 2 回現れ、初期値 2 と 6 が op で合成されて 8
    Tree seg(std::vector<Item>{ {1, 5, 4}, {3, 2, 3}, {3, 8, 1}, {7, 5, 2}, {7, 5, 6}, {9, 1, 5} });
    seg.size();                // 5（異なる点の個数）
    seg.all_prod();            // 21
    seg.prod(1, 8, 2, 9);      // 16 = 4 + 3 + 1 + 8。(9, 1) は x が範囲外
    seg.prod(0, 100, 6, 100);  // 1。端点は未登録の座標でもよい。y >= 6 の点は (3, 8) だけ

    // ID は、登録した点を (x, y) の昇順に並べた番号。未登録の座標は -1
    const int i = seg.id(7, 5);  // 3
    seg.point(i);              // {7, 5}
    seg.id(7, 6);              // -1（contains(7, 6) は false）
    seg.get(7, 5);             // 8
    seg.get(7, 6);             // 0。未登録の点の取得は e()（更新はできない）

    // 登録済みの点の更新。ID でも座標でも指定できる
    seg.add(i, 2);             // (7, 5) が 8 + 2 = 10
    seg.set(3, 2, 10);         // (3, 2) が 3 から 10 に置き換わる
    seg.get(i);                // 10
    seg.prod(1, 8, 2, 9);      // 25 = 4 + 10 + 1 + 10

    // 境界探索。y が [0, 10) の点を、max_right_x は x の小さい列から、min_left_x は大きい列から順に積へ加える
    seg.max_right_x(0, 0, 10, le14);   // 3。x = 1 までの積は 4、x = 3 の列を加えると 15 で le14 が偽
    seg.max_right_x(8, 0, 10, le14);   // std::nullopt。x >= 8 の積は 5 のまま
    seg.min_left_x(100, 0, 10, le14);  // 7。x = 9 までの積は 5、x = 7 の列を加えると 15 で偽

    seg.clear();               // 全点の値を e() に戻す。登録した点は残る
    seg.size();                // 5
    seg.all_prod();            // 0

    // 座標だけを登録する（値はすべて e()）。同じ座標は 1 つにまとめられる
    Tree blank(std::vector<std::pair<int, int>>{ {0, 0}, {5, 5}, {0, 0} });
    blank.size();              // 2
    blank.add(5, 5, 3);
    blank.prod(0, 10, 0, 10);  // 3
}
```

## API 早見表

`CompressedSegtree2D<S, op, e, Coord>` の `S` は値の型、`op` は可換モノイドの演算、`e` は単位元を返す関数で、[Segtree](Segtree.hpp.html) と同じ形で渡します。`Coord` は座標の型で、既定は `long long` です。64 bit 以内の整数型なら表を使って探索を速くし、それ以外の型は `<` による比較だけで扱います（比較の仕様は [仕組み](#仕組み) を参照）。

表の `x`、`y`、`xl` などは `Coord`、`v` は `S`、`i` は点の ID（`int`）です。時間の $M$ は構築に渡す点の個数（重複を含む）、$N$ は異なる点の個数、$X$ は異なる $x$ 座標の個数です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `CompressedSegtree2D()` | 点を持たない空の木を作る。 | $O(1)$ |
| `CompressedSegtree2D(coords)` | `std::vector<std::pair<Coord, Coord>>` の座標を登録する。値はすべて `e()`。重複した座標は 1 つにまとめる。 | $O(M\log(M+1))$ |
| `CompressedSegtree2D(initial)` | `std::vector<std::tuple<Coord, Coord, S>>` の `(x, y, 初期値)` を登録する。同じ座標の初期値は `op` で合成する。 | $O(M\log(M+1))$ |
| `size()` / `empty()` | 登録した異なる点の個数 $N$、$N=0$ か。 | $O(1)$ |
| `id(x, y)` | 点の ID（$0$ 以上 $N$ 未満）。未登録なら $-1$。 | $O(\log(N+1))$ |
| `contains(x, y)` | 登録済みか。 | $O(\log(N+1))$ |
| `point(i)` | ID `i` の点の `std::pair<Coord, Coord>`。 | $O(1)$ |
| `get(i)` | ID `i` の点の値。 | $O(1)$ |
| `get(x, y)` | 点の値。未登録なら `e()`。 | $O(\log(N+1))$ |
| `set(i, v)` / `set(x, y, v)` | 点の値を `v` に置き換える。点は登録済みであること。 | $O(\log(N+1)\log(X+1))$ |
| `add(i, v)` / `add(x, y, v)` | 点の値を `op(現在値, v)` にする。点は登録済みであること。 | $O(\log(N+1)\log(X+1))$ |
| `all_prod()` | 全点の積。点がなければ `e()`。 | $O(1)$ |
| `prod(xl, xr, yl, yr)` | $xl\le x<xr$、$yl\le y<yr$ の点の積。該当する点がなければ `e()`。 | $O(\log(N+1)\log(X+1))$ |
| `max_right_x(xl, yl, yr, f)` | $x\ge xl$ の側へ列ごとに広げ、初めて `f` が偽になる $x$。なければ `std::nullopt`。 | $O(\log(N+1)\log(X+1))$ |
| `min_left_x(xr, yl, yr, f)` | $x<xr$ の側へ列ごとに広げ、初めて `f` が偽になる $x$。なければ `std::nullopt`。 | $O(\log(N+1)\log(X+1))$ |
| `clear()` | 全点の値を `e()` に戻す。登録した点は残る。 | $O(N\log(X+1))$ |

## 仕様

### 点の登録と ID

- 更新できるのは構築時に登録した点だけで、後から増やせません。更新する座標を先に読めるなら、初期値 `e()` で登録しておきます（[Verify](#verify) の Point Add Rectangle Sum がこの形です）。
- 同じ座標は 1 つの点にまとめます。座標だけを渡す構築では重複を取り除き、初期値つきの構築では同じ座標の初期値を `op` で合成します。
- ID は、異なる点を $(x,y)$ の辞書順（$x$ の昇順、同じなら $y$ の昇順）に並べた $0$ 始まりの番号で、構築後は変わりません。`id(x, y)` と `point(i)` で座標と相互に変換できます。
- 未登録の座標でも、`get(x, y)` は `e()` を返し、`contains` は `false`、`id` は $-1$ を返します。しかし `set(x, y, v)` と `add(x, y, v)` は登録済みの点にしか使えません。この座標版は登録済みの点だけを探す専用の探索で ID を求めるので、未登録の座標を渡すと、その探索中の `assert` が失敗します（`NDEBUG` 下では検査されず未定義動作）。未登録かもしれない点は、先に `contains` で確かめます。
- 値が `e()` の点も登録済みで、`size()` に数えます。`clear()` は全点の値を `e()` に戻すだけで、登録した点は残ります。

### 矩形積

`prod(xl, xr, yl, yr)` は、$xl\le x<xr$ かつ $yl\le y<yr$ を満たす登録済みの点の値の積です。引数は $x$ の範囲、$y$ の範囲の順で、密な盤面の `top, bottom, left, right`（[GridRect](../Others/GridRect.hpp.html)）と同じ並びですが、`GridRect` は受け取りません。Library Checker の Rectangle Sum のように `l d r u` の順で与えられる矩形は、`prod(l, r, d, u)` に並べ替えます。

端点は登録していない座標でもかまいません。該当する点がなければ（$xl=xr$ や $yl=yr$ の場合を含む）`e()` を返します。右端は含まれないので、$x$ または $y$ が `Coord` の最大値の点は `prod` では選べません（`all_prod` には含まれます）。

### 境界探索

同じ $x$ を持つ登録済みの点の集まりを、以下では列と呼びます。

`max_right_x(xl, yl, yr, f)` は、$x\ge xl$ かつ $yl\le y<yr$ の点を、$x$ の小さい列から順に 1 列ずつ積へ加え、`f(積)` が初めて偽になる列の $x$ を返します。`min_left_x(xr, yl, yr, f)` は、$x<xr$ の点を $x$ の大きい列から順に加え、同じように探します。最後まで偽にならなければ `std::nullopt` です。

戻り値は、`f` が偽になる列の $x$ 座標そのもの（登録済みの点の座標）です。整数座標なら、`f` を満たす最も広い範囲は、`max_right_x` が $x$ を返したとき $[xl,x)$、`min_left_x` が $x$ を返したとき $[x+1,xr)$ です。`Segtree2D` の `min_left` は `f` を満たす最小の左端（この $x$ の次）を返すので、戻り値の意味が異なります。

`f` は `S` を受け取る、副作用のない関数やラムダで、`f(e())` が真、かつ範囲を広げると真から偽へ高々 1 回だけ変わる（単調な）ものにします。`f` に渡すのは、同じ $x$ の点をすべて加えた積だけで、列の途中までの積は渡しません。探索は $x$ 方向だけです。$y$ 方向に探したいときは、$x$ と $y$ を入れ替えた木を別に作ります。

## 制約・注意

- `op` は可換にします。`add` は各ノードへ `op` で直接合成し、同じ座標の初期値も順序を決めずに合成するためです。行列積のような非可換な演算は使えません。`S` の値が溢れないようにするのは呼び出し側の責任です。
- `Coord` が 64 bit 以内の整数型以外のときは、`<` だけを使います（`==` は不要）。`<` は狭義弱順序であれば十分で、`!(a < b) && !(b < a)` のとき同じ座標とみなします。
- 構築に渡す `std::vector` の要素型は、`std::pair<Coord, Coord>` または `std::tuple<Coord, Coord, S>` に一致させます。`Coord` が既定の `long long` のとき、`std::tuple<int, int, long long>` の `vector` は渡せないので、`Coord` に `int` を指定します。
- 次の前提は `assert` で検査します。`NDEBUG` 下では検査されず、違反すると未定義動作です。ID が $0\le i<N$（`get`・`set`・`add`・`point`）、座標で指定する `set`・`add` の点が登録済みであること、`prod` の $xl\le xr$ と $yl\le yr$、境界探索の $yl\le yr$ と `f(e())` が真であること。
- 点の個数 $N$ は `int` に収まる範囲です。超えると `std::length_error` を送出します。

## 計算量

記号は API 早見表のとおりで、`op`・`e`・`f` の呼び出しは $O(1)$ とします。各操作の時間は表に記したとおりです。

- 構築は $O(M\log(M+1))$ 時間です。並べ替えと重複の除去が $O(M\log(M+1))$、木の構築が $O(N\log(X+1))$ です。入力がすでに $(x,y)$ の辞書順なら全体の並べ替えは省きますが、木の構築は必要です。`std::vector` は値渡しなので、`std::move` で渡すとコピーしません。
- 座標の探索（`id`・`contains`・`get`・`prod` などの端点の位置）は、座標の型によらず最悪 $O(\log(N+1))$ です。
- 構築後に保持する空間は $O(N\log(X+1))$ です。構築中は、重複を含む入力と一時領域で $O(M)$ も使います。`S` の配列は $N>0$ のとき $2N(D+1)$ 個です。$D$ は実際の外側の木の高さで、$\lceil\log_2 X\rceil$ 以下です。$N=X=2\times10^5$ なら $D=14$ で $6.0\times10^6$ 個になり、`S` が 8 byte なら約 48 MB です。ほかに、順位の対応表などの `int` の配列が $O(N(D+1))$ 個あります。
- $x$ と $y$ のどちらを $x$ にしてもよいなら、異なる座標の数が少ない方を $x$ にすると、最悪計算量の上界 $\log(X+1)$ を小さくできます。これは目安です。実際の高さ $D$、速度、空間は点の偏りや 16 点での分割打ち切りにも左右され、必ず小さくなるとは限りません。

## 仕組み

外側は、異なる $x$ を圧縮して並べた区間を二等分していく二分木です。各ノードは、その区間の点を $y$ の昇順に並べた列と、その列を葉とする内側のセグメント木を持ちます。各点は、根から自分の列に至るすべてのノードに、1 つずつ別の葉として現れます。同じ $y$ の点も、木の葉では別に持ちます。そのため `set` は、各ノードの葉を書き換えて親を再計算するだけで済み、逆元は要りません。

外側の木は、区間が 1 列だけ、または区間の点が計 16 個以下になったところで分割を止めます。この葉は、点を $y$ の昇順に並べた内側の木だけを持ちます。そのため、外側の木の高さ $D$ は $\lceil\log_2 X\rceil$ 以下です。点の偏りによっては、この打ち切りで低くなることがあります。

`prod` は、外側で $x$ の範囲を $O(\log(X+1))$ 個のノードに分け、各ノードの内側の木から $y$ の範囲の積を取ります。$y$ の範囲の位置は、根で端点を探索するだけで、親から子へは「左の子に入る先頭 $i$ 個の点の数」の表で $O(1)$ に写します（fractional cascading）。根の探索は、重複を除いた $y$ の列に対して行います。$y$ に重複があるときだけ、その結果を葉での先頭の順位に戻す表を使います。

$x$ の範囲の端が分割を止めた葉の途中にあるときは、その葉の点のうち範囲内のものだけを足します。このとき各点の内側の木での順位を保存してあり、探索せずに葉を直接読めます。境界探索も同じ構造を使い、`f` は列ごとに判定します。

### 座標の探索

$x$ の列と、重複を除いた $y$ の列の探索には、同じ仕組みを使います。

- 64 bit 以内の整数型は、先頭からの距離の上位ビットで区画に分ける表を引き、その区画の中だけを探します。端の少数を除くと値域が大きく縮まる場合に限り、その外れ値を別に探します。座標が連続する整数なら、差から直接位置を求められ、表が不要なこともあります。各軸の異なる座標が 64 個以上集まった区画には、その中の値域で作った局所的な表も持ちます。
- 区画に残った候補が少ない場合は、条件によってまとめて比較します。それ以外は二分探索です。
- それ以外の型は `<` による二分探索だけです。

どの場合も最悪 $O(\log(N+1))$ 時間です。表は構築時の座標の列から作り、`set` / `add` の座標版は登録済みの点を探す専用の経路を通ります。

## Verify

- [Library Checker: Rectangle Sum](https://judge.yosupo.jp/problem/rectangle_sum)（`tests/verify/segtree2d/rectangle_sum.test.cpp`）: 点をすべて初期値つきで登録し、クエリ `l d r u` を `prod(l, r, d, u)` で答えます。`Coord` は `int`、`S` は `long long` です。
- [Library Checker: Point Add Rectangle Sum](https://judge.yosupo.jp/problem/point_add_rectangle_sum)（`tests/verify/segtree2d/compressed_point_add_rectangle_sum.test.cpp`）: 初期の点に加えて、更新クエリの座標を値 `0` で先に登録します。その後、更新は `add(x, y, w)`、矩形和は `prod(x, r, y, u)` で答えます。`Coord` は `int`、`S` は `long long` です。
- `tests/segtree2d.cpp`: 和と最大値（逆元なし）について、2 種類の構築、ID と座標による `get` / `set` / `add`、`clear`、`prod`、`max_right_x`、`min_left_x` を、愚直な実装と乱択比較します。座標には `LLONG_MIN` と `LLONG_MAX` を含みます。座標の探索については、点が密集する区画や 64 点前後の区画の切り替わり、重複した $y$、1 つの $y$ に点が集中する場合、`unsigned long long` の最大値付近、`<` だけを持つ型、空の木、整列済みで重複を含む初期値も確かめます。
