---
title: EulerTourIndex
documentation_of: //Graph/EulerTourIndex.hpp
---

## 概要

根付き木で、部分木が占める DFS 順の区間（`in`, `out`）、LCA（`lca`）、$k$ 個上の祖先（`kth_ancestor`）、パス上の $k$ 番目の頂点（`jump`）を求めます。頂点や辺の値は持たないので、値の更新と集計には、このクラスを継承する [EulerTour_Monoid](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Monoid.hpp.html) などを使います。使い分けは [EulerTour](https://mkr33m.github.io/mkreem_library/Graph/EulerTour.hpp.html) を参照してください。`Graph/EulerTour.hpp` を include すると、このクラスを `EulerTour` とも書けます。

## 使用例

```cpp
#include <iostream>
#include "Graph/EulerTourIndex.hpp"

int main() {
    Tree<> tree(5);       // 根は 0。tree.build() は不要。
    tree.add_edge(0, 1);  // 辺 ID 0
    tree.add_edge(0, 2);  // 辺 ID 1
    tree.add_edge(1, 3);  // 辺 ID 2
    tree.add_edge(1, 4);  // 辺 ID 3

    EulerTourIndex tour(tree);  // DFS 順は 0, 1, 3, 4, 2
    std::cout << tour.in(1) << ' ' << tour.out(1) << '\n';  // 1 4。頂点 1 の部分木は [1, 4)
    std::cout << tour.lca(3, 2) << ' ' << tour.jump(3, 2, 3) << '\n';  // 0 2。3 → 1 → 0 → 2 の 3 歩先は 2
    // 根を 3 に変えたときの頂点 1 の部分木は、DFS 順の [0, 2) と [3, 5)
    tour.for_subtree(1, 3, false, [](int l, int r) { std::cout << l << ' ' << r << '\n'; });  // 0 2 と 3 5
}
```

## 操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `EulerTourIndex(tree)` | `Tree<W>` から構築する。根は `tree.get_root()` | $O(N)$ |
| `size()`, `get_root()`, `depth(v)`, `parent(v)` | 頂点数 $N$、根、根からの辺数、親（根は $-1$） | $O(1)$ |
| `in(v)`, `out(v)`, `vertex_at(t)` | `v` の部分木が占める DFS の行きがけ順（0 始まり）の半開区間 `[in(v), out(v))`。`vertex_at(t)` は `t` 番目の頂点 | $O(1)$ |
| `subtree_range(v)`, `subtree_size(v)`, `is_ancestor(u, v)` | 区間の組 `{in, out}`、`out(v) - in(v)`、`u` が `v` の祖先か（`u == v` も真） | $O(1)$ |
| `enter(v)`, `leave(v)` | 各頂点に入る・出るを 1 イベントとして並べた長さ $2N$ の列での位置（0 始まり）。`enter(v) = 2 * in(v) - depth(v)`、`leave(v) = 2 * out(v) - depth(v) - 1`。`v` の部分木は両端を含む `[enter(v), leave(v)]` | $O(1)$ |
| `vertex_to_edge(v)`, `edge_to_vertex(i)`, `edge_pos(i)` | 親から `v` に入る辺の ID（根は $-1$）、辺 `i` の子側の頂点、辺 `i` の DFS 順の位置（`in(edge_to_vertex(i))` に等しく $1,\ldots,N-1$） | $O(1)$ |
| `chain_head(v)`, `chain_pos(v)` | `v` を含む heavy path（HL 分解の経路）の先頭と、heavy path を先頭から順に並べた列での位置 | $O(1)$ |
| `lca(u, v)` | 最近共通祖先 | $O(\log N)$ |
| `kth_ancestor(v, k)` | `k` 個上の祖先（`k = 0` は `v`）。`k < 0` か `k > depth(v)` なら $-1$ | $O(\log N)$ |
| `jump(u, v, k)` | `u` から `v` への最短パスで、`u` から `k` 歩進んだ頂点（`k = 0` は `u`）。`k` が負かパスの辺数より大きいと $-1$ | $O(\log N)$ |
| `for_subtree(v, r, edges, visit)`, `for_outside(v, edges, visit)` | 根を `r` にしたときの `v` の部分木、根を変えない `v` の部分木の外側を、DFS 順の区間として `visit` に渡す（下記） | $O(\log N)$, $O(1)$ |

## 注意

- 入力は $N-1$ 本の辺からなる木（$N\ge1$）で、`add_edge` で張った連結な無向木か、`add_directed_edge(u, v)` で親 `u` から子 `v` へ張った外向き有向木のどちらかです。有向木は、根 `tree.get_root()` から有向辺だけで全頂点に到達できることが条件です。辺 ID は追加順の $0,\ldots,N-2$ で、$N=1$ は辺なしで構築できます。非連結（有向木では、根から到達できない頂点がある場合）、辺の過不足、$N=0$、根が範囲外のときは `std::invalid_argument`、$N$ が `INT_MAX / 2` を超えると `std::length_error` を投げます。DFS 順は隣接リストの順で、`tree.build()` の有無によりません。`tree.build()` 済みの木は、`build()` の結果をそのまま使うので、`build()` の後に辺を変更しない前提です。構築後は `tree` を参照しません。
- 頂点は $0\le v<N$、辺 ID は $0\le i<N-1$、DFS 順の位置は $0\le t<N$ とします。範囲外は `assert` で検査します（`NDEBUG` を定義すると検査しません）。`kth_ancestor` と `jump` の範囲外の `k` だけは $-1$ を返します。
- `for_subtree`, `for_outside` は、対象が DFS 順で占める半開区間 `[lo, hi)` を左から順に `visit(lo, hi)` へ渡します（0〜2 回で、空区間は渡しません）。`edges` が偽なら頂点（位置は `in(v)`）、真なら辺（位置は `edge_pos(i)`）です。辺は両端が対象に入るものだけで、境界をまたぐ辺は含みません。`for_subtree` は根を `r` に変えても DFS 順は元のままで、対象の集合だけが変わります。時間は `visit` の処理を除きます。
- `chain_head`, `chain_pos` は、`lca`, `kth_ancestor`, `jump` が heavy path をたどるための順序で、`in`, `out` の DFS 順とは別です。部分木の区間には `in`, `out` を使います。
