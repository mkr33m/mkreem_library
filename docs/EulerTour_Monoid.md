---
title: EulerTour_Monoid
documentation_of: //Graph/EulerTour_Monoid.hpp
---

## 概要

根付き木で、ある頂点の部分木に入る頂点や辺の和・最大値などを取得します。`prod_vertex(v)` は `v` 自身を含み、`prod_edge(v)` は親から `v` に入る辺を除きます。

## 使用例

```cpp
#include "Graph/EulerTour_Monoid.hpp"

int add(int a, int b) { return a + b; }
int zero() { return 0; }

int main() {
    Tree<int> tree(3);  // 根は 0。
    tree.add_edge(0, 1, 2);
    tree.add_edge(1, 2, 3);

    EulerTour_Monoid<int, add, zero> tour(tree);
    tour.set_vertex(1, 4);
    tour.set_vertex(2, 7);
    int vertices = tour.prod_vertex(1);  // 11。頂点 1 と 2 の和。
    int edges = tour.prod_edge(1);       // 3。辺 1–2 の重み。
}
```

## テンプレート引数

```cpp
template <typename S, S (*op)(S, S), S (*e)()>
struct EulerTour_Monoid;
```

`S` はモノイドの要素型、`op` は結合的な演算、`e()` は両側単位元です。交換法則は不要です。

## コンストラクタ

```cpp
EulerTour_Monoid(const Tree<S>& T);
```

`T` には頂点数 $N\ge1$ の無向木を渡します。辺の重みの型が `S` の `Tree<S>` が必要です。このコンストラクタは `T[v]` と `T.get_root()` だけを使うため、`T.build()` は不要です。根は `T.get_root()` を使い、辺 ID は $0,\ldots,N-2$ とします。頂点値は `e()`、辺値は `T` に格納されたコストから初期化します。`T` は参照で保持します。構築時間は $O(N\log(N+1))$、空間は $O(N)$ です。DFS は明示的なスタックで行います。

## 操作

```cpp
void set_vertex(int v, S val);
void add_vertex(int v, S val);
S get_vertex(int v);
void set_edge(int i, S val);
void add_edge(int i, S val);
S get_edge(int i);
S prod_vertex(int v);
S prod_edge(int v);
```

- `set_vertex`, `set_edge` は対象の値を `val` に設定します。`add_vertex`, `add_edge` は古い値を `old` として `op(old, val)` に更新します。`get_vertex`, `get_edge` は現在の値を返します。
- `prod_vertex(v)` は、`v` を含む部分木の頂点値を DFS の行きがけ順に畳み込みます。
- `prod_edge(v)` は、両端が `v` の部分木に属する辺の値を、子の行きがけ順に畳み込みます。葉では `e()` です。

$0\le v<N$、$0\le i<N-1$。演算と値のコピーを $O(1)$ として `get_vertex`, `get_edge` は $O(1)$ 時間、その他の操作は $O(\log(N+1))$ 時間です。基底のセグメント木の添字が `int` に収まる入力サイズを用いてください。

## アルゴリズム

部分木に含まれる頂点は DFS の行きがけ順で連続します。その区間の積をセグメント木で求めます。
