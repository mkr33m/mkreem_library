---
title: RerootingDP
documentation_of: //DataStructure/RerootingDP.hpp
---

## 概要

木のすべての頂点を根としたときの DP 値を求めます。根を $0$ とした帰りがけの DFS で子側の寄与を求め、次の DFS で隣接リストに沿った前方積と後方積を使って親側の寄与を渡します。

## テンプレート引数

```cpp
template <class Tree, class T, class Merge, class AddEdge, class AddRoot>
struct RerootingDP;
```

`Tree` は `size()` と添字アクセスを持ち、`G[v]` が `.to` を持つ辺の添字付き隣接リストを返す型です。頂点 $0$ を含む非空の連結な無向木を渡します。

`T` は DP 値の型です。`merge(a, b)` は結合的で、`id` は両側単位元です。隣接リスト順に畳み込むため交換法則は不要です。`add_vertex(x, v)` は辺の寄与を畳み込んだ `x` に頂点 `v` の情報を反映します。`add_edge(x, e)` は辺をまたぐ寄与を作ります。同じ辺の両方向の計算に、DFS の親から子への隣接要素 `e` を渡すため、`e.from` と `e.to` から遷移方向を推定するコールバックには注意が必要です。

## コンストラクタと操作

```cpp
RerootingDP(Tree& G, Merge merge, AddEdge add_edge, AddRoot add_vertex, T id);
T get(int v);
```

構築時にすべての答えを求めます。`get(v)` は $0\le v<N$ に対して頂点 `v` を根とした結果を返します。公開メンバ `ans` に全頂点の結果、`bottom_up_dp` に頂点 $0$ を根にしたときの部分木の値が入ります。`G`, `merge`, `add_edge`, `add_vertex`, `id`, `N` も公開されています。`G` は参照で保持します。

コールバックと値のコピーが $O(1)$ なら、構築の時間・追加空間は $O(N)$、`get` は $O(1)$ 時間です。再帰の深さは木の高さに比例します。
