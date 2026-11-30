---
title: RerootingDP
documentation_of: //DataStructure/RerootingDP.hpp
---

## 概要

根を全頂点に変えた場合の木 DP を一度に求めます。隣から来る値の合成、辺を通る処理、頂点を含める処理を渡すと、`get(v)` で頂点 `v` を根とした答えを取得できます。

## 使用例

```cpp
#include "Graph/Graph.hpp"
#include "DataStructure/RerootingDP.hpp"

Graph<int> tree(3);
tree.add_edge(0, 1, 2);
tree.add_edge(1, 2, 3);
// 各頂点から最も遠い頂点までの距離を求める。
RerootingDP dp(tree,
    [](int a, int b) { return std::max(a, b); },
    [](int d, const auto& e) { return d + e.cost; },
    [](int d, int) { return d; },
    0);
auto farthest = dp.ans;  // {5, 3, 5}
```

## テンプレート引数

```cpp
template <class Tree, class T, class Merge, class AddEdge, class AddRoot>
struct RerootingDP;
```

`Tree` は `size()` と添字アクセスを持ち、`G[v]` が `.to` を持つ辺の添字付き隣接リストを返す型です。空グラフ、または頂点 $0$ を含む連結な無向木を渡します。

`T` は DP 値の型です。`merge(a, b)` は結合的で、`id` は両側単位元です。隣接リスト順に畳み込むため交換法則は不要です。`add_vertex(x, v)` は辺の寄与を畳み込んだ `x` に頂点 `v` の情報を反映します。`add_edge(x, e)` は寄与を受け取る頂点 `v` の隣接リストの辺 `e` と、寄与を渡す隣接頂点 `e.to` 側の DP 値 `x` を受け取ります。反対方向の寄与には、もう一方の頂点の隣接リストにある辺が渡ります。

## コンストラクタと操作

```cpp
RerootingDP(Tree& G, Merge merge, AddEdge add_edge, AddRoot add_vertex, T id);
T get(int v);
```

構築時にすべての答えを求めます。`get(v)` は $0\le v<N$ に対して頂点 `v` を根とした結果を返します。公開メンバ `ans` に全頂点の結果、`bottom_up_dp` に頂点 $0$ を根にしたときの部分木の値が入ります。`G`, `merge`, `add_edge`, `add_vertex`, `id`, `N` も公開されています。`G` は参照で保持します。

コールバックと値のコピーが $O(1)$ なら、構築の時間・追加空間は $O(N)$、`get` は $O(1)$ 時間です。処理には反復を使います。

## アルゴリズム

子から親の順に部分木の値を求め、親から子の順に親側の寄与を渡します。隣接リストに沿った前方積と後方積を使い、特定の枝を除いた寄与を計算します。
