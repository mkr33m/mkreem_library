---
title: EulerTour_Monoid
documentation_of: //Graph/EulerTour_Monoid.hpp
---

## 概要

根付き木の頂点と辺にモノイドの値を載せ、1 点の更新と、部分木・部分木の外側・任意の 2 頂点間の経路の積の取得を行います。`op` は結合的であればよく、交換法則は不要です。積の順序は、部分木などでは DFS の行きがけ順、経路では `u` から `v` の順です。逆元があるなら [EulerTour_AbelianGroup](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_AbelianGroup.hpp.html)（可換群）か [EulerTour_Group](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Group.hpp.html)（非可換群）、区間への作用が必要なら [EulerTour_Lazy](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Lazy.hpp.html) を使います。`in`, `out`, `lca`, `jump` など [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html) の関数も継承しています。

## 使用例

```cpp
#include <iostream>
#include <string>
#include "Graph/EulerTour_Monoid.hpp"

std::string cat(std::string a, std::string b) { return a + b; }  // 非可換
std::string nil() { return ""; }

int main() {
    Tree<> tree(5);  // 根は 0。辺 ID は add_edge の順に 0, 1, 2, 3
    tree.add_edge(0, 1);
    tree.add_edge(0, 2);
    tree.add_edge(1, 3);
    tree.add_edge(1, 4);
    // 頂点の値は頂点番号順、辺の値は辺 ID 順。DFS の行きがけ順は 0, 1, 3, 4, 2
    EulerTour_Monoid<std::string, cat, nil> tour(tree, {"a", "b", "c", "d", "e"}, {"", "Y", "X", ""});
    std::cout << tour.prod_vertex(1) << '\n';          // bde
    std::cout << tour.prod_vertex(1, 3) << '\n';       // abec（根を 3 としたときの頂点 1 の部分木）
    std::cout << tour.path_prod_vertex(3, 2) << '\n';  // dbac（3 → 1 → 0 → 2 の順）
    std::cout << tour.path_prod_edge(3, 2) << '\n';    // XY（辺 1–3 と辺 0–2）
}
```

## テンプレート引数とコンストラクタ

テンプレート引数は `template <typename S, S (*op)(S, S), S (*e)()>` です。`S` は要素型、`op` は結合的な演算、`e()` は両側単位元で、`op` と `e` は関数として渡します。`Tree<W>`（`W` は任意）から `(tree)`, `(tree, vertex_values)`, `(tree, vertex_values, edge_values)` の 3 通りで構築できます。`vertex_values` は頂点番号順（長さ $N$）、`edge_values` は辺 ID 順（長さ $N-1$）です。省略した頂点の値は `e()` です。省略した辺の値は、`std::is_constructible_v<S, const W&>` が真ならその辺のコスト（`add_edge` の既定は 1）、偽なら `e()` です。自作の構造体では辺の値も明示すると確実です。

`tree` は頂点数 $N\ge1$ の木で、根は `tree.get_root()`、辺 ID は $0,\ldots,N-2$（`add_edge` の呼び出し順）です。`build()` の有無は問いません。構築後は `tree` を参照しません。子の順序は隣接リスト順（`build()` 済みなら `get_order()` の順）です。値の個数が合わない、木が連結でない、辺 ID が不正なときは `std::invalid_argument` を投げます。時間・空間とも $O(N)$ です。

## 操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `get_vertex(v)`, `get_edge(i)` | 現在の値 | $O(1)$ |
| `set_vertex(v, x)`, `set_edge(i, x)`, `add_vertex(v, x)`, `add_edge(i, x)` | `set` は値を `x` にし、`add` は `op(旧値, x)` にする | $O(\log N)$ |
| `all_prod_vertex()`, `all_prod_edge()` | 全頂点・全辺の積 | $O(1)$ |
| `prod_vertex(v)`, `prod_edge(v)` | 部分木 `v` の頂点（`v` 自身を含む）・辺の積。別名 `prod_subtree_vertex(v)`, `prod_subtree_edge(v)` | $O(\log N)$ |
| `prod_vertex(v, r)`, `prod_edge(v, r)` | 根を `r` に取り替えたときの部分木 `v` の頂点・辺の積。別名 `prod_subtree_vertex(v, r)`, `prod_subtree_edge(v, r)` | $O(\log N)$ |
| `prod_descendants_vertex(v)`, `prod_outside_vertex(v)`, `prod_outside_edge(v)` | `v` を除く子孫の頂点の積、部分木 `v` の外側の頂点・辺の積 | $O(\log N)$ |
| `path_prod_vertex(u, v)`, `path_prod_edge(u, v)` | `u` から `v` への経路上の頂点・辺を、この順に掛けた積。`u == v` なら頂点は `u` の値、辺は `e()`。`prepare_path_vertex()`, `prepare_path_edge()` で補助木を先に構築できる | 初回 $O(N)$、以降 $O(\log^2 N)$ |
| `max_right_vertex(v, pred)`, `max_right_edge(v, pred)`, `min_left_vertex(v, pred)`, `min_left_edge(v, pred)` | `max_right` は部分木の先頭から伸ばして、積が `pred` を満たす最大の右端、`min_left` は末尾から伸ばして、満たす最小の左端（DFS 順の位置） | $O(\log N)$ |
| `find_first_vertex(v, pred)`, `find_first_edge(v, pred)`, `find_last_vertex(v, pred)`, `find_last_edge(v, pred)` | `first` は先頭、`last` は末尾から伸ばして初めて `pred` が偽になる頂点（辺は辺 ID）。最後まで真なら $-1$ | $O(\log N)$ |

`v`, `u`, `r` は頂点番号 $0\le v<N$、`i` は辺 ID $0\le i<N-1$、`x` は `S` です。戻り値は、`get_vertex`, `get_edge`, `all_prod_*`, `prod_*`, `path_prod_*` が `S`、`set_*`, `add_*`, `prepare_path_*` が `void`、`max_right_*`, `min_left_*`, `find_*` が `int` です。範囲外の添字は未定義動作です（`NDEBUG` なしでは `assert` で止まります）。時間は `op` とコピーを $O(1)$ として数えます。

- 辺の積は、両端がともに対象の頂点集合に入る辺だけを掛けます。`prod_edge(v)` は `v` の親辺を、`prod_outside_edge(v)` は境界の辺を含みません。
- `prod_vertex(v, r)`, `prod_edge(v, r)` は DFS をやり直さず、元の DFS 順のまま対象の集合だけを入れ替えます。`v == r` なら全体、`v` が（元の根から見て）`r` の祖先なら `v` から `r` に向かう子の部分木を除いた残り、それ以外は元の部分木です。
- 探索の範囲は、頂点が `[in(v), out(v))`、辺が `[in(v) + 1, out(v))` の DFS 順の半開区間（以下 $[l,r)$）です。`max_right_*`, `min_left_*` が返すのはこの区間の境界 $p$（$l\le p\le r$）なので、無条件に `vertex_at(p)` はできません。初めて `pred` が偽になる要素の位置は、`max_right_*` が $p<r$ のとき $p$、`min_left_*` が $p>l$ のとき $p-1$ で、そうでなければ区間全体で `pred` が真です。頂点番号や辺 ID が直接必要なら `find_*` を使ってください。`pred` は `S` を受け取り `bool` を返し、`pred(e())` が真で、部分木の外側を含む DFS 順の配列全体で単調（一度偽になれば、伸ばしても真に戻らない）である必要があります。
- 経路用の補助木は頂点用と辺用が別で、最初の `path_prod_*`（または `prepare_path_*`）で構築します。構築後は `set_*`, `add_*` が補助木も更新します（追加で $O(\log N)$）。

## アルゴリズム

部分木は DFS 順の連続区間なので、頂点用と辺用（辺は子頂点の位置に置く）の 2 本のセグメント木で積を求めます。根の取り替えと外側は、区間を高々 2 つに分けて順に掛けます。経路積は重軽分解の鎖の順に並べた別のセグメント木で求め、各ノードに（正順の積, 逆順の積）を持たせて、上る向きの区間には逆順の積を使います。これで非可換でも経路の順に掛けられ、時間は $O(\log^2 N)$ です。
