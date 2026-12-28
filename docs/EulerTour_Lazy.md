---
title: EulerTour_Lazy
documentation_of: //Graph/EulerTour_Lazy.hpp
---

## 概要

根付き木の頂点と辺を DFS の行きがけ順に並べ、[LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) で管理します。部分木、その外側、根を別の頂点に取り替えたときの部分木について、頂点または辺への作用の一括適用と積の取得を $O(\log N)$ で行えます。経路への作用や経路の積はないので、経路の積は [EulerTour_Monoid](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Monoid.hpp.html) や [EulerTour_Group](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Group.hpp.html) などを使ってください。`in`、`out`、`lca` などの添字計算は、基底の [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html) のものをそのまま呼べます。

## 使用例

```cpp
#include "Graph/EulerTour_Lazy.hpp"
#include <iostream>
#include <vector>

struct Sum { long long value, count; };  // count は要素数（mapping が使う）
Sum add(Sum x, Sum y) { return {x.value + y.value, x.count + y.count}; }
Sum zero() { return {0, 0}; }
Sum shift(long long d, Sum x) { return {x.value + d * x.count, x.count}; }  // 全要素に d を足す
long long compose(long long f, long long g) { return f + g; }  // g のあとに f を作用させる
long long no_shift() { return 0; }

int main() {
    Tree<> tree(4);  // 根は 0。辺 ID は add_edge の呼び出し順に 0, 1, 2
    tree.add_edge(0, 1);
    tree.add_edge(0, 2);
    tree.add_edge(1, 3);
    EulerTour_Lazy<Sum, add, zero, long long, shift, compose, no_shift> tour(tree, std::vector<Sum>(4, {1, 1}));
    tour.apply_subtree_vertex(1, 10);  // 頂点 1, 3 に +10
    tour.apply_vertex(3, 5);           // 頂点 3 に +5。値は頂点 0, 1, 2, 3 の順に 1, 11, 1, 16
    std::cout << tour.prod_subtree_vertex(1).value << '\n';     // 27
    std::cout << tour.prod_outside_vertex(1).value << '\n';     // 2（頂点 0 と 2）
    std::cout << tour.prod_subtree_vertex(1, 3).value << '\n';  // 13（根を 3 にすると頂点 1 の部分木は 0, 1, 2）
}
```

## 型と構築

- テンプレート引数は `S, op, e, F, mapping, composition, id` の順で、意味と条件は `LazySegtree` と同じですが、自前の `LazySegtree` と違って第 7 引数の `id` は省略できません。`composition(f, g)` は先に `g`、あとに `f` を作用させる合成です。`mapping` は `mapping(f, x)` のほかに、区間の長さを受け取る `mapping(f, x, len)` も使えます。使用例は前者なので、区間和への加算では `S` に要素数を持たせています。
- コンストラクタは `(tree)`、`(tree, vertex_values)`、`(tree, vertex_values, edge_values)` です。`tree` は `Tree<W>` で、`build()` は不要です。根は `tree.get_root()`、辺 ID は `add_edge` の呼び出し順に $0,\ldots,N-2$ で、辺は子側の頂点に対応します。
- `vertex_values` は頂点番号順で長さ $N$、`edge_values` は辺 ID 順で長さ $N-1$ です。省略した頂点は `e()` です。省略した辺は、`std::is_constructible_v<S, const W&>` が真なら `tree` のコスト、偽なら `e()` です。辺を使うなら明示するのが確実です。構築は $O(N)$ です。

## 操作

`v` は頂点、`i` は辺 ID、`r` は新しい根、`f` は作用、`x` は `S` の値です。辺の対象は、両端がともに対象の頂点集合に入る辺です（外側の辺に、境界をまたぐ `v` の親辺は含まれません）。

| 範囲 | 更新 | 取得 |
|---|---|---|
| 1 点 | `apply_vertex(v, f)` / `apply_edge(i, f)` | `get_vertex(v)` / `get_edge(i)` |
| 全体 | | `all_prod_vertex()` / `all_prod_edge()` |
| `v` の部分木 | `apply_subtree_vertex(v, f)` / `apply_subtree_edge(v, f)` | `prod_subtree_vertex(v)` / `prod_subtree_edge(v)`（別名 `prod_vertex(v)` / `prod_edge(v)`） |
| `v` を除く子孫（頂点のみ） | `apply_descendants_vertex(v, f)` | `prod_descendants_vertex(v)` |
| 根を `r` にしたときの `v` の部分木 | `apply_subtree_vertex(v, f, r)` / `apply_subtree_edge(v, f, r)` | `prod_subtree_vertex(v, r)` / `prod_subtree_edge(v, r)`（別名 `prod_vertex(v, r)` / `prod_edge(v, r)`） |
| `v` の部分木の外側 | `apply_outside_vertex(v, f)` / `apply_outside_edge(v, f)` | `prod_outside_vertex(v)` / `prod_outside_edge(v)` |
| 1 点を `x` に置換 | `set_vertex(v, x)` / `set_edge(i, x)` | |
| 1 点を `op(現在の値, x)` に更新 | `add_vertex(v, x)` / `add_edge(i, x)` | |

## 注意

- `max_right_vertex(v, pred)`、`max_right_edge(v, pred)` は、`v` の部分木の列（頂点は $[\mathrm{in}(v), \mathrm{out}(v))$、辺は $[\mathrm{in}(v)+1, \mathrm{out}(v))$）を先頭から伸ばして `pred` が真のままでいられる右端を、行きがけ順の位置で返します。`min_left_vertex`、`min_left_edge` は末尾から伸ばしたときの左端です。
- `find_first_vertex(v, pred)`、`find_first_edge(v, pred)` は、先頭から伸ばして初めて `pred` が偽になる頂点（辺は辺 ID）を返し、偽にならなければ `-1` です。`find_last_vertex`、`find_last_edge` は末尾から伸ばした場合です。
- 探索は `LazySegtree` の `max_right`、`min_left` の結果を部分木の範囲に切り詰めます。`pred` は `bool(S)` で、`pred(e())` が真、かつ部分木の外も含む列全体で単調（区間を伸ばすと真から偽にしか変わらない）にしてください。
- 積は元の根での行きがけ順に `op` で合成します。根を `r` に替えても順序は変わらず、対象の集合だけが変わります。`op` が非可換のときは注意してください。
- 全体取得の `all_prod_*` は $O(1)$ です。`op`、`mapping`、`composition`、`pred` を $O(1)$ として、上の表のそれ以外の更新・取得（`get_*` と `add_*` を含む）と探索は $O(\log N)$ です。
- $N<1$、連結でない木、辺 ID の不整合、配列長の不一致は `std::invalid_argument`、$N>\lfloor(2^{31}-1)/2\rfloor=1073741823$（`EulerTourIndex` と同じ上限）は `std::length_error` です。範囲外の頂点・辺の番号は `assert` で検査します（`NDEBUG` では未定義動作）。
