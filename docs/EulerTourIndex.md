---
title: EulerTourIndex
documentation_of: //Graph/EulerTourIndex.hpp
---

## 概要

根付き木で、部分木が占める DFS 順の区間（`in`, `out`）、LCA（`lca`）、$k$ 個上の祖先（`kth_ancestor`）、パス上の $k$ 番目の頂点（`jump`）を求めます。さらに、パスを heavy path 順の $O(\log N)$ 個の区間に分けて列挙する `for_each_path` と、パス上で条件を満たす最初の頂点・辺を探す `find_first_on_path` を持つので、HL 分解としても使えます（別名 `HeavyLightDecomposition`）。

頂点や辺の値は持たないので、値の更新と集計には、このクラスを継承する [EulerTour_Monoid](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Monoid.hpp.html) などを使います。使い分けは [EulerTour](https://mkr33m.github.io/mkreem_library/Graph/EulerTour.hpp.html) を参照してください。`Graph/EulerTour.hpp` を include すると、このクラスを `EulerTour` とも書けます。パス上の積だけなら `EulerTour_Monoid` の `path_prod_*` で足ります。パスへの区間作用や、任意のデータ構造との組み合わせには `for_each_path` を使います。

第 2 引数に `Order::HeavyFirst` を渡すと、DFS 順を「重い子の部分木を先に訪れる順」に変え、`in(v)` と `chain_pos(v)` が一致します。部分木の区間 `[in(v), out(v))` とパスの区間（`for_each_path`）を同じ添字で扱えるので、パスと部分木の両方を 1 つのデータ構造で処理できます。パスと部分木の両方への区間作用は、この順序で作った [HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) が使えます。

## 使用例

部分木の区間、LCA、パス上の $k$ 番目の頂点です。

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

パスへの加算と和です。頂点 `v` の値を位置 `chain_pos(v)` に置いた遅延セグ木（[LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) の `RangeAddSetSum`）と組み合わせます。

```cpp
#include <iostream>
#include "Graph/EulerTourIndex.hpp"
#include "DataStructure/LazySegtree.hpp"

int main() {
    Tree<> tree(5);
    tree.add_edge(0, 1);  // 辺 ID 0
    tree.add_edge(0, 2);  // 辺 ID 1
    tree.add_edge(2, 3);  // 辺 ID 2
    tree.add_edge(2, 4);  // 辺 ID 3
    HeavyLightDecomposition hld(tree);  // EulerTourIndex の別名

    // in 順に並べた頂点は 0, 1, 2, 3, 4。heavy path は 0 → 2 → 3、1、4 なので、chain_pos 順に並べた頂点は 0, 2, 3, 1, 4。
    std::cout << hld.in(1) << ' ' << hld.chain_pos(1) << '\n';  // 1 3

    RangeAddSetSum<long long> seg(5);  // 位置 chain_pos(v) に頂点 v の値を置く
    hld.for_each_path(1, 3, [&](int l, int r) { seg.add(l, r, 10); });  // 1, 0, 2, 3 に 10 を足す

    long long total = 0;  // 1 → 0 → 2 → 4 の値の和
    hld.for_each_path(1, 4, [&](int l, int r, bool rev) {
        std::cout << l << ' ' << r << ' ' << rev << '\n';  // 3 4 1、0 2 0、4 5 0 の順
        total += seg.sum(l, r);
    });
    std::cout << total << '\n';  // 30（10 + 20 + 0）

    // 4 → 2 → 0 → 1 のうち、値が 10 以上の最初の頂点
    auto small = [](const auto& node) { return node.max < 10; };
    int first = hld.find_first_on_path(4, 1, false, [&](int l, int r, bool rev) {
        if (seg.max(l, r) < 10) return -1;  // この区間にはない
        return rev ? seg.min_left(r, small) - 1 : seg.max_right(l, small);
    });
    std::cout << first << '\n';  // 2
}
```

`Order::HeavyFirst` で作ると、同じ列で部分木とパスを扱えます。上の木（辺 0-1, 0-2, 2-3, 2-4）で、パスへの加算と部分木の和を、1 つの列に対して行います。

```cpp
#include <iostream>
#include "Graph/EulerTourIndex.hpp"
#include "DataStructure/LazySegtree.hpp"

int main() {
    Tree<> tree(5);
    tree.add_edge(0, 1);
    tree.add_edge(0, 2);
    tree.add_edge(2, 3);
    tree.add_edge(2, 4);
    EulerTourIndex tour(tree, EulerTourIndex::Order::HeavyFirst);

    // 既定の順序の頂点は 0, 1, 2, 3, 4。HeavyFirst は重い子 2 の部分木を先に置くので 0, 2, 3, 4, 1。
    std::cout << tour.in(1) << ' ' << tour.chain_pos(1) << '\n';  // 4 4
    std::cout << tour.in(2) << ' ' << tour.out(2) << '\n';        // 1 4。頂点 2 の部分木は [1, 4)

    RangeAddSetSum<long long> seg(5);  // 位置 in(v) に頂点 v の値を置く
    tour.for_each_path(1, 4, [&](int l, int r, bool rev) {
        std::cout << l << ' ' << r << ' ' << rev << '\n';  // 4 5 1、0 2 0、3 4 0 の順
        seg.add(l, r, 10);  // 1, 0, 2, 4 に 10 を足す
    });
    auto [lo, hi] = tour.subtree_range(2);
    std::cout << seg.sum(lo, hi) << '\n';  // 20。頂点 2, 3, 4 のうち、2 と 4 の分
}
```

## 操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `EulerTourIndex(tree, order = Order::Adjacency)` | `Tree<W>` から構築する。根は `tree.get_root()`。`order` は DFS 順の選び方（下記） | $O(N)$ |
| `size()`, `get_root()`, `depth(v)`, `parent(v)` | 頂点数 $N$、根、根からの辺数、親（根は $-1$） | $O(1)$ |
| `in(v)`, `out(v)`, `vertex_at(t)` | `v` の部分木が占める DFS の行きがけ順（0 始まり）の半開区間 `[in(v), out(v))`。`vertex_at(t)` は `t` 番目の頂点 | $O(1)$ |
| `subtree_range(v)`, `subtree_size(v)`, `is_ancestor(u, v)` | 区間の組 `{in, out}`、`out(v) - in(v)`、`u` が `v` の祖先か（`u == v` も真） | $O(1)$ |
| `enter(v)`, `leave(v)` | 各頂点に入る・出るを 1 イベントとして並べた長さ $2N$ の列での位置（0 始まり）。`enter(v) = 2 * in(v) - depth(v)`、`leave(v) = 2 * out(v) - depth(v) - 1`。`v` の部分木は両端を含む `[enter(v), leave(v)]` | $O(1)$ |
| `vertex_to_edge(v)`, `edge_to_vertex(i)`, `edge_pos(i)` | 親から `v` に入る辺の ID（根は $-1$）、辺 `i` の子側の頂点、辺 `i` の DFS 順の位置（`in(edge_to_vertex(i))` に等しく $1,\ldots,N-1$） | $O(1)$ |
| `chain_head(v)`, `chain_pos(v)` | `v` を含む heavy path の先頭と、全 heavy path を並べた列での `v` の位置（0 始まり、根は 0）。heavy path は、各頂点から部分木が最大の子（同じ大きさなら DFS 順で先の子）へ進む経路で、既定の順序では先頭の DFS 順に 1 本ずつ連続して置く。`HeavyFirst` では `in(v)` と一致する | $O(1)$ |
| `chain_vertex_at(p)`, `chain_edge_pos(i)` | `chain_pos` が `p` の頂点（`chain_pos` の逆）、辺 `i` を置く位置（`chain_pos(edge_to_vertex(i))` に等しく $1,\ldots,N-1$）。`HeavyFirst` では `vertex_at(p)`, `edge_pos(i)` と一致する | $O(1)$ |
| `lca(u, v)` | 最近共通祖先（下記） | $O(\log N)$ |
| `kth_ancestor(v, k)` | `k` 個上の祖先（`k = 0` は `v`）。`k < 0` か `k > depth(v)` なら $-1$ | $O(\log N)$ |
| `jump(u, v, k)` | `u` から `v` への最短パスで、`u` から `k` 歩進んだ頂点（`k = 0` は `u`）。`k` が負かパスの辺数より大きいと $-1$ | $O(\log N)$ |
| `for_each_path(u, v, edges, visit)`, `for_each_path(u, v, visit)` | `u` から `v` へのパス上の頂点（`edges` が真なら辺）を `chain_pos` 順の区間 `[l, r)` に分け、`u` から `v` へ進む順に `visit(l, r)` か `visit(l, r, rev)` へ渡す。`edges` を省くと頂点（下記） | 区間は $O(\log N)$ 個 |
| `find_first_on_path(u, v, edges, search)` | `for_each_path` と同じ区間を同じ順に `search(l, r, rev)` へ渡し、最初に $-1$ 以外を返した位置の頂点 ID（`edges` が真なら辺 ID）を返す。どこも $-1$ なら $-1$（下記） | `search` の呼び出しは $O(\log N)$ 回 |
| `for_subtree(v, r, edges, visit)`, `for_outside(v, edges, visit)` | 根を `r` にしたときの `v` の部分木、根を変えない `v` の部分木の外側を、DFS 順の区間として `visit` に渡す（下記） | $O(\log N)$, $O(1)$ |

## 注意

- 入力は $N-1$ 本の辺からなる木（$N\ge1$）で、`add_edge` で張った連結な無向木か、`add_directed_edge(u, v)` で親 `u` から子 `v` へ張った外向き有向木のどちらかです。有向木は、根 `tree.get_root()` から有向辺だけで全頂点に到達できることが条件です。辺 ID は追加順の $0,\ldots,N-2$ で、$N=1$ は辺なしで構築できます。非連結（有向木では、根から到達できない頂点がある場合）、辺の過不足、$N=0$、根が範囲外のときは `std::invalid_argument`、$N$ が `INT_MAX / 2` を超えると `std::length_error` を投げます。既定の DFS 順は隣接リストの順で、`tree.build()` の有無によりません（`HeavyFirst` は下記）。`tree.build()` 済みの木は、`build()` の結果をそのまま使うので、`build()` の後に辺を変更しない前提です。構築後は `tree` を参照しません。
- 頂点は $0\le v<N$、辺 ID は $0\le i<N-1$、DFS 順の位置は $0\le t<N$、`chain_pos` の位置は $0\le p<N$ とします。範囲外は `assert` で検査します（`NDEBUG` を定義すると検査しません）。`kth_ancestor` と `jump` の範囲外の `k` だけは $-1$ を返します。
- `for_subtree`, `for_outside` は、対象が DFS 順で占める半開区間 `[lo, hi)` を左から順に `visit(lo, hi)` へ渡します（0〜2 回で、空区間は渡しません）。`edges` が偽なら頂点（位置は `in(v)`）、真なら辺（位置は `edge_pos(i)`）です。辺は両端が対象に入るものだけで、境界をまたぐ辺は含みません。`for_subtree` は根を `r` に変えても DFS 順は元のままで、対象の集合だけが変わります。時間は `visit` の処理を除きます。

### DFS 順の選び方（`Order`）

- `Order::Adjacency`（既定）: 隣接リストの順に訪れる DFS 順です。`in`, `out` の順序と `chain_pos` の順序は別なので、部分木とパスを同じデータ構造で扱うことはできません。
- `Order::HeavyFirst`: 各頂点で、重い子（部分木が最大の子。同じ大きさなら隣接リストで先の子）を最初に訪れ、残りの子は隣接リストの順に訪れる DFS 順です。この順序を `in`, `out`, `vertex_at`, `edge_pos` に使うので、`in(v) == chain_pos(v)`, `vertex_at(t) == chain_vertex_at(t)`, `edge_pos(i) == chain_edge_pos(i)` が成り立ち、heavy path は連続した位置になります。
- 2 つの違いは並び順だけです。`in`, `out`, `vertex_at`, `enter`, `leave`, `edge_pos`, `subtree_range`, `for_subtree`, `for_outside` の値は変わりますが、部分木の頂点の集合、`depth`, `parent`, `lca`, `kth_ancestor`, `jump`、各頂点が属する heavy path、`for_each_path` が渡す頂点（辺）の並びは変わりません。構築は $O(N)$ のままです。
- 既定の順序が従来のままなのは、`EulerTour_Monoid` など従来の `EulerTour_*` に限ります。`HeavyLightLazy` と `HeavyLightLazyMonoid` は `HeavyFirst` 固定です。

### パスの列挙（`for_each_path`, `find_first_on_path`）

- `visit(l, r)` と `visit(l, r, rev)` のどちらでも渡せます（戻り値は使いません）。区間は `u` から `v` へ進む順に渡され、空区間は渡しません。`rev` が真の区間は、パスが位置 `r - 1` から `l` へ、根に近づく向きに通ります。偽なら `l` から `r - 1` へ、根から遠ざかる向きです。非可換な積では、区間ごとに順方向と逆方向の積を持ち、`rev` で選びます。
- 頂点（`edges` が偽）は位置 `chain_pos(x)` の頂点 `x` で、`chain_vertex_at(p)` で戻せます。辺（`edges` が真）は子側の頂点の位置 `chain_edge_pos(i)` に置き、位置 `p` の辺 ID は `vertex_to_edge(chain_vertex_at(p))` です。LCA の位置は辺に含めないので、`u == v` なら辺の区間は 1 つもありません。辺の位置は $1,\ldots,N-1$ で、根の位置 $0$ は辺に使いません。
- パスは、有向木でも辺の向きを使わず、無向の木の最短パスです。`u == v` なら頂点の区間は `[chain_pos(u), chain_pos(u) + 1)` の 1 つです。
- `find_first_on_path` の `search(l, r, rev)` は、その区間を `rev` の向きにたどって最初に条件を満たす位置を返し、なければ $-1$ を返します。見つかった位置は `[l, r)` に入る必要があります（`assert`）。最初に $-1$ 以外が返った時点で打ち切るので、以降の区間は渡されません。区間の長さに比例する時間を使わないよう、セグ木の `max_right`（`rev` が偽）や `min_left`（`rev` が真。戻り値から 1 を引く）で探します。`search` は 3 引数の呼び出しだけを受け付けます。
- `chain_head`, `chain_pos` は、`lca`, `kth_ancestor`, `jump` と `for_each_path` が heavy path をたどるための順序です。既定の `Order::Adjacency` では `in`, `out` の DFS 順とは別で、部分木の区間は `in`, `out`、パスは `chain_pos` で扱い、DFS 順は heavy path とは連続しません。同じ値を部分木とパスの両方で扱うなら、順序ごとに別のデータ構造が要ります。`Order::HeavyFirst` なら `in(v) == chain_pos(v)` なので、1 つのデータ構造で足ります。

### 上る側の選び方（`lca`, `for_each_path`, `find_first_on_path`）

- `lca` と `for_each_path` は、`u` 側と `v` 側の現在の頂点が属する heavy path を、それぞれ `chain_pos` で比べます。位置が大きい（後ろの）側だけを、その heavy path の先頭の親へ進めます。頂点の深さや先頭の深さは比べません。同じ heavy path に着いたら、その上で位置が小さい側が LCA で、`for_each_path` では 2 点の間の区間が残りです。
- この進め方が LCA を飛び越えないのは、heavy path を先頭の DFS 順に置いているからです（`HeavyFirst` では、重い子を先に訪れる DFS 順がそのまま `chain_pos` で、同じ性質が成り立ちます）。異なる heavy path では、位置が大きい側の先頭は、もう一方の頂点の祖先になりません。祖先なら、その先頭を含む heavy path のほうが先に置かれるはずだからです。よって LCA はその先頭より真に上にあり、親へ進んでも LCA に届く前に通り過ぎることはありません。
- `for_each_path` で渡す区間の向きと順序は、どちらの側を進めたかによりません。`u` 側で上った区間は、位置 `r - 1` から `l` へ進む `rev` が真で、`u` から近い順に渡します。`v` 側の区間は上った順に控えておき、同じ heavy path の区間を渡した後に、LCA に近い側から `rev` が偽で渡します。同じ heavy path の区間は、`u` の位置が `v` より後ろなら `rev` が真、そうでなければ偽です。
- 辺では、同じ heavy path の区間から LCA の位置（位置が小さいほう）を除きます。上った区間は先頭を含み、先頭の辺は先頭から親への辺です。
- `find_first_on_path` だけは、位置ではなく先頭の深さを比べます。`u` 側の先頭が `v` 側以上に深いとき `u` 側を進め、そうでなければ `v` 側を進めます。途中で打ち切る検索では、`u` 側が深いのに `v` 側ばかり先に進めないようにするためです（実装のコメントによる）。渡す区間とその順序は `for_each_path` と同じで、計算量も変わりません。

## Verify

- Library Checker「Vertex Set Path Composite」: 頂点ごとに 1 次関数を持ち、区間ごとに順方向・逆方向の合成を `rev` で選びます（`tests/verify/tree_features/vertex_set_path_composite.test.cpp`）。
- Library Checker「Lowest Common Ancestor」: `build()` 済みの有向木から構築し、[VirtualTree](https://mkr33m.github.io/mkreem_library/Graph/VirtualTree.hpp.html) 経由の `lca` を [LCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) の結果と照合します（`tests/verify/tree_features/lca.test.cpp`）。
- 性能・照合テスト: `tests/perf_EulerTourIndex.cpp`（引数なしで、$N\le31$ の木の全頂点対について `lca`, `kth_ancestor`, `jump`, `for_each_path`（頂点・辺）, `find_first_on_path` を愚直解と比較します。`--check` は $N=2\times10^5$ の各形状の照合値、`--bench` はさらに所要時間を出します）。
- 回帰テスト（`HeavyFirst`）: `tests/contest_hld_topk.cpp`（ランダムな木で、既定の順序が隣接リスト順の DFS 順になること、`HeavyFirst` の `vertex_at`, `chain_vertex_at`, `in`, `chain_pos`, `out`, `edge_pos` が、重い子を先に訪れる DFS 順と一致することを確認します。[HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) 経由です）。
- 回帰テスト: `tests/tree_features.cpp`（ランダムな頂点対のパスの頂点・辺の順序、`find_first_on_path` の $k$ 番目、`HeavyLightDecomposition` 別名、有向木、`tree.build()` の有無、長さ $2\times10^5$ のパス）。
