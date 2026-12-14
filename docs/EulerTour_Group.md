---
title: EulerTour_Group
documentation_of: //Graph/EulerTour_Group.hpp
---

## 概要

頂点の値や辺の重みを変えながら、根から頂点までのパスの和などを取得します。頂点の集計は `prod_vertex`、辺の集計は `prod_edge` です。

## 使用例

```cpp
#include "Graph/EulerTour_Group.hpp"

int add(int a, int b) { return a + b; }
int zero() { return 0; }
int neg(int x) { return -x; }

int main() {
    Tree<int> tree(3);
    tree.add_edge(0, 1, 2);   // 辺 ID 0
    tree.add_edge(1, 2, 3);   // 辺 ID 1

    EulerTour_Group<int, add, zero, neg> tour(tree);
    int distance = tour.prod_edge(2);  // 5。0 → 1 → 2 の辺の和。
    tour.set_vertex(0, 7);
    tour.set_vertex(1, 4);
    int points = tour.prod_vertex(2);   // 11。根 0 と終点 2 を含む。
}
```

## テンプレート引数

```cpp
template <typename S, S (*op)(S, S), S (*e)(), S (*inv)(S)>
struct EulerTour_Group;
```

`S` は群の要素型、`op` は結合的な演算、`e()` は両側単位元です。`inv(s)` は `s` の両側逆元を返します。交換法則は不要です。

## コンストラクタ

```cpp
EulerTour_Group(const Tree<S>& T);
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
- `prod_vertex(v)` は、根から `v` までの頂点の値を根からの順で畳み込みます。根と `v` を含みます。
- `prod_edge(v)` は、根から `v` までの辺の値を経路順に畳み込みます。`v` が根なら `e()` です。

$0\le v<N$、$0\le i<N-1$。演算と値のコピーを $O(1)$ として `get_vertex`, `get_edge` は $O(1)$ 時間、その他の操作は $O(\log(N+1))$ 時間です。基底のセグメント木の添字が `int` に収まる入力サイズを用いてください。

## アルゴリズム

各頂点や辺の値を入場時刻に、逆元を退場時刻に置きます。ある頂点の入場までを畳み込むと、すでに退場した部分木の積は単位元に打ち消され、根からのパスの積が残ります。
