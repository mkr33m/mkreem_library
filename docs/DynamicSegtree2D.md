---
title: DynamicSegtree2D
documentation_of: //DataStructure/DynamicSegtree2D.hpp
---

二次元平面の整数座標にある点の値を一点ずつ更新しながら、長方形領域の積を求める動的セグメント木です。更新する座標を事前に知る必要がないので、強制オンラインの問題や、座標が $10^9$ や $10^{18}$ のように大きい問題でも使えます。更新は、値を置き換える `set` と、`op` で合成する `add` です。長方形 $[xl,xr)\times[yl,yr)$ の積は `prod`、全体の積は `all_prod` で求めます。一度も更新していない点の値は `e()` です。演算は可換モノイド（和、最小、最大、XOR など）で、逆元は要りません。長方形への一括更新、境界探索、点の列挙はありません。C++17 以降で使えます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 更新する点を先に知らない。座標が大きい、または負。更新は一点、問い合わせは長方形の積 | `DynamicSegtree2D`（このページ） |
| 更新しうる座標を最初に全て読める。長方形の積に加えて、境界探索 `max_right_x` / `min_left_x` も使いたい | [CompressedSegtree2D](CompressedSegtree2D.hpp.html) |
| 座標が $0$ 始まりの小さな盤面で、全マスを持てる。上下左右の境界探索も使いたい | [Segtree2D](Segtree2D.hpp.html) |
| 密な盤面で、長方形への作用と一点の値の取得 | [DualSegtree2D](DualSegtree2D.hpp.html) |
| 密な盤面で、長方形への加算と長方形の和 | [RectangleAddSum2D](RectangleAddSum2D.hpp.html) |

## 使用例

```cpp
#include <iostream>

#include "DataStructure/DynamicSegtree2D.hpp"

long long sum(long long a, long long b) { return a + b; }
long long zero() { return 0; }

int main() {
    // x は [0, 10^9)、y は [-10^9, 10^9)。更新する座標は事前に知らせない
    DynamicSegtree2D<long long, sum, zero> seg(0, 1000000000, -1000000000, 1000000000);
    std::cout << seg.empty() << '\n';                // 1（まだ更新していない）

    seg.add(5, -3, 10);
    seg.add(5, -3, 4);                               // add は合成する。(5, -3) は 10 + 4 = 14
    seg.add(999999999, 999999999, 7);
    seg.set(2, 100, 20);
    seg.set(2, 100, 1);                              // set は置き換える。(2, 100) は 1
    std::cout << seg.get(5, -3) << '\n';             // 14
    std::cout << seg.get(5, 0) << '\n';              // 0（更新していない点は e()）
    std::cout << seg.size() << '\n';                 // 3（更新した異なる点の数）
    std::cout << seg.all_prod() << '\n';             // 22（14 + 1 + 7）

    // prod(xl, xr, yl, yr) は x ∈ [xl, xr)、y ∈ [yl, yr) にある点の積
    std::cout << seg.prod(0, 6, -10, 10) << '\n';    // 14（(5, -3) だけ）
    std::cout << seg.prod(0, 6, -10, 101) << '\n';   // 15（(2, 100) も入る）
    std::cout << seg.prod(3, 5, -10, 10) << '\n';    // 0（x = 5 は半開区間の外）

    seg.set(7, 7, 0);                                // 単位元を代入した点も数える
    std::cout << seg.size() << '\n';                 // 4
    seg.clear();                                     // 全ての更新を消す
    std::cout << seg.size() << ' ' << seg.all_prod() << '\n';  // 0 0
}
```

`prod` の引数は、$x$ の範囲、$y$ の範囲の順に、どちらも半開区間で渡します。`l d r u` の順に読んだ値は `prod(l, r, d, u)` に並べ替えて渡します（`tests/verify/segtree2d/point_add_rectangle_sum.test.cpp`）。密な盤面向けの [Segtree2D](Segtree2D.hpp.html) の `prod(top, bottom, left, right)` と並びが同じで、$x$ が行、$y$ が列に当たります。

## API 早見表

テンプレート引数は `DynamicSegtree2D<S, op, e, Coord = long long>` です。コンストラクタで指定する範囲を座標範囲と呼びます。$N$ は更新した異なる点の数、$H$、$W$ は座標範囲の幅（$xr-xl$、$yr-yl$。2 引数版では $h$、$w$）で、`op` と値のコピーは $O(1)$ とします。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `DynamicSegtree2D(h, w)` | $x\in[0,h)$、$y\in[0,w)$ の空の木を作る | $O(1)$ |
| `DynamicSegtree2D(xl, xr, yl, yr)` | $x\in[xl,xr)$、$y\in[yl,yr)$ の空の木を作る | $O(1)$ |
| `set(x, y, v)` | 点 $(x,y)$ の値を `v` に置き換える | 償却 $O(\log(H+1)\log(W+1))$ |
| `add(x, y, v)` | 点 $(x,y)$ の値を `op(get(x, y), v)` にする | 償却 $O(\log(H+1)\log(W+1))$ |
| `get(x, y)` | 点 $(x,y)$ の値。更新していなければ `e()` | $O(\log(H+1)+\log(W+1))$ |
| `prod(xl, xr, yl, yr)` | $[xl,xr)\times[yl,yr)$ にある点の積。点がなければ `e()` | 最悪 $O(\log(H+1)\log(W+1))$ |
| `all_prod()` | 全ての点の積（座標範囲全体の `prod` と同じ）。更新がなければ `e()` | $O(1)$ |
| `size()` | 更新した異なる点の数 $N$（`std::size_t`）。単位元を代入した点も数える | $O(1)$ |
| `empty()` | 更新がなければ真（`size() == 0` と同じ） | $O(1)$ |
| `clear()` | 全ての更新を消す。座標範囲は変わらない | 確保済みのノード数に比例 |

## 制約・計算量

### 制約

- `op` は結合的かつ可換な二項演算、`e()` は単位元を返す関数です。どちらも副作用のない関数で、テンプレート引数に関数名で渡します。`op` の引数は値渡しでも `const S&` でもかまいません。内部では値を座標順に合成しないので、非可換な演算には使えません。
- `Coord` は `bool` 以外の整数型で、符号の有無は問いません。テストでは `int`、`long long`、`unsigned long long` を確認しています。`[LLONG_MIN, LLONG_MAX)` のように、幅が `Coord` の最大値を超える範囲も指定できます。
- コンストラクタには $xl\le xr$、$yl\le yr$（2 引数版は $h,w\ge0$）を渡します。座標範囲は半開区間なので、更新と `get` に使える座標は $xl\le x<xr$、$yl\le y<yr$ です。`xr`、`yr` そのものは使えず、`long long` の最大の座標は `LLONG_MAX - 1` です。
- `prod` の 4 引数は、座標範囲に収まる半開区間にします。左端は右端以下で、空の範囲の積は `e()` です。
- 範囲の条件は `assert` で検査します。`NDEBUG` の下では検査されず、動作は保証されません。
- 値の合成で `S` がオーバーフローしないようにするのは、呼び出し側の責任です。
- 既定コンストラクタはありません。

### 計算量と領域

時間は API 早見表のとおりです。更新は、ノード領域の確保を含めて償却 $O(\log(H+1)\log(W+1))$ で、`prod` は最悪でもこの時間です。

領域は $O(1+N\log(H+1))$ です。ノードは、外側の木の行ノードと、内側の木の列ノードの 2 種類で、どちらも高々 $N(\lceil\log_2 H\rceil+1)$ 個です。列ノードは `S` を 2 個持ちます。座標範囲の広さは、時間と領域の対数の項にしか影響しません。ノードは 2048 個ずつのブロックで確保するので、再確保で一時的に倍のメモリを使うことはありません。行ノード、列ノードの個数はそれぞれ $2^{32}-1$ 個までで、超えると `std::length_error` を送出します。通常はメモリ制限が先に問題になります。

## 注意

- 点は消せません。`set(x, y, e())` のように単位元を代入した点も `size()` に数えられ、ノードも残ります。同じ点を何度更新しても `size()` とノードは増えず、増えるのは異なる点を更新したときだけです。全て消すには `clear()` を使います。
- `get` と `prod` は点を作りません。更新していない点は `e()` として扱います。
- `op` が最小なら、`add` は値を下げるだけの更新、`set` は値を上げることもできる更新です。最大では逆になります。
- 木のコピーは全ノードの複製です。関数には参照で渡してください。

## 仕組み

- 外側は $x$ 方向、内側は $y$ 方向の動的セグメント木です。どちらも区間を中点で二分し、必要になった子だけを作ります。外側の各ノードが、内側の木を 1 つ持ちます。
- 外側の区間に点が 1 つしかない間は、その区間を子に分けず葉のままにします。2 点目が同じ区間に入ったときに初めて、既にある点を子へ下ろします。ただし幅 1 の区間（$x$ が 1 通り）は、何点あっても葉のままで、内側の木に $y$ ごとの値を持ちます。
- 内側の木は、異なる $y$ 1 つにつきノードを 1 個だけ使い、各ノードは自分の $y$ の値と部分木の積を持ちます。葉でない外側のノードの内側の木には、その $x$ の区間にある点を $y$ ごとに合成した値が入ります。
- `add` は、経路上のノードに `op` で `v` を合成します。`set` は、葉の値を置き換えたあと、経路上の外側の各ノードで、その $y$ の値を左右の子の値の合成から求め直します。どちらも逆元を使いません。

## Verify

- Library Checker [Point Add Rectangle Sum](https://judge.yosupo.jp/problem/point_add_rectangle_sum): `tests/verify/segtree2d/point_add_rectangle_sum.test.cpp`。`DynamicSegtree2D<long long, sum, zero, int>` を $x,y\in[0,10^9+1)$ の範囲で作り、最初の点も問い合わせの更新も `add` で入れ、長方形の和を `prod(l, r, d, u)` で求めます。
- 単体テスト: `tests/dynamic_segtree2d.cpp`。和と最小値の 2 種類の演算で、`std::map` による総当たりと `set`、`add`、`get`、`prod`、`all_prod`、`size`、`empty`、`clear` を比べます。座標の型は `int`、`long long`、`unsigned long long` で、型の最小・最大に近い座標や、コピーと代入が元の木に影響しないことも確認します。
