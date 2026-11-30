---
title: EulerTour_Monoid
documentation_of: //Graph/EulerTour_Monoid.hpp
---

## 概要

木の DFS 順とセグメント木で、頂点を根とする部分木の頂点と辺の積を管理します。部分木は DFS の行きがけ順で連続するため、その区間の積を求めます。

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

`T` には頂点数 $N\ge1$ の無向木を渡します。根は `T.get_root()` を使い、辺 ID は $0,\ldots,N-2$ とします。頂点値は `e()`、辺値は `T` に格納されたコストから初期化します。`T` は参照で保持します。`Tree.hpp` が使う `std::tie` のため、`<tuple>` を先にインクルードしてください。構築時間は $O(N\log(N+1))$、空間は $O(N)$ です。DFS の再帰深さは木の高さに比例します。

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
