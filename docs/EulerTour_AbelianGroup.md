---
title: EulerTour_AbelianGroup
documentation_of: //Graph/EulerTour_AbelianGroup.hpp
---

## 概要

頂点や辺の値を一点更新しながら、可換群の積（和、XOR など）を求めます。根からの経路、2 頂点間の経路、部分木、部分木の外側の積を、どれも $O(\log N)$ で取得できます。和は `EulerTourSum`、XOR は `EulerTourXor` を使うと演算の指定が要りません。演算が非可換なら [`EulerTour_Group`](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Group.hpp.html)、逆元がなければ [`EulerTour_Monoid`](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Monoid.hpp.html) を使います。`lca` などの木の情報は [`EulerTourIndex`](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html) から継承しています。

## 使用例

```cpp
#include "Graph/EulerTour_AbelianGroup.hpp"
#include <iostream>
#include <vector>

int main() {
    Tree<long long> tree(5);
    tree.add_edge(0, 1, 1);  // 辺 ID 0
    tree.add_edge(0, 2, 2);  // 辺 ID 1
    tree.add_edge(1, 3, 4);  // 辺 ID 2
    tree.add_edge(1, 4, 8);  // 辺 ID 3
    std::vector<long long> values = {1, 2, 4, 8, 16};  // 頂点 0..4 の値
    EulerTourSum<> tour(tree, values);                 // 辺の値は重み 1, 2, 4, 8 から始まる

    std::cout << tour.path_sum_vertex(3, 2) << '\n';     // 15 = 8 + 2 + 1 + 4
    std::cout << tour.path_sum_edge(3, 2) << '\n';       // 7 = 4 + 1 + 2
    std::cout << tour.subtree_sum_vertex(1, 3) << '\n';  // 23。根を 3 にしたときの 1 の部分木は頂点 0, 1, 2, 4
    std::cout << tour.prod_outside_edge(1) << '\n';      // 2。1 の部分木の外側の辺は辺 1 だけ（境界の辺 0 は除く）
    tour.add_vertex(3, 100);
    std::cout << tour.path_sum_vertex(3, 2) << '\n';     // 115
}
```

## 操作

| 操作 | 意味 | 時間 |
|---|---|---|
| `EulerTour_AbelianGroup<S, op, e, inv> t(tree, vertex_values, edge_values)` | 構築。後ろの 2 引数は省略できます | $O(N)$ |
| `get_vertex(v)`, `get_edge(i)` | 現在の値 | $O(1)$ |
| `set_vertex(v, x)`, `set_edge(i, x)` | 値を `x` に置き換える | $O(\log N)$ |
| `add_vertex(v, x)`, `add_edge(i, x)` | 値を `op(old, x)` に置き換える | $O(\log N)$ |
| `prod_vertex(v)`, `prod_edge(v)` | 根から `v` までの積 | $O(\log N)$ |
| `ancestor_prod_vertex(a, v)`, `ancestor_prod_edge(a, v)` | 祖先 `a` から `v` までの積 | $O(\log N)$ |
| `path_prod_vertex(u, v)`, `path_prod_edge(u, v)` | `u` と `v` を結ぶ経路の積。`u == v` の辺は `e()` | $O(\log N)$ |
| `prod_subtree_vertex(v[, r])`, `prod_subtree_edge(v[, r])` | `v` の部分木の積。`r` を渡すと、根を `r` としたときの部分木 | $O(\log N)$ |
| `prod_descendants_vertex(v)` | `v` を除く子孫の頂点の積 | $O(\log N)$ |
| `prod_outside_vertex(v)`, `prod_outside_edge(v)` | `v` の部分木の外側の積 | $O(\log N)$ |
| `all_prod_vertex()`, `all_prod_edge()` | 全頂点・全辺の積 | $O(\log N)$ |

## 仕様と注意

- `op` は結合的かつ可換、`e()` は単位元、`inv(x)` は `x` の逆元です。いずれも関数名で渡します。
- `tree` は頂点数 $N\ge1$ の連結な木で、`build()` は不要です。構築時にだけ読み、保持しません。根は `tree.get_root()`、辺 ID は `add_edge` の呼び出し順です。非連結、閉路、多重辺などで木でない場合や、配列の長さが違う場合は `std::invalid_argument` を投げます。空間は $O(N)$ です。
- `vertex_values` は長さ $N$ で頂点番号順、`edge_values` は長さ $N-1$ で辺 ID 順です。省略すると頂点は `e()`、辺は `S` を `tree` の重みの型 `W` から構築できればその重み、できなければ `e()` から始まります。`Tree<>` の重みは省略時 1 なので、`S` が整数型なら辺の初期値は 1 です。
- 辺は子側の頂点に結びつきます。`prod_edge(v)`, `prod_subtree_edge(v)` などの `v` は頂点番号で、辺 ID を取るのは `get_edge`, `set_edge`, `add_edge` だけです。頂点の積は端点を含みます。辺の積は、両端が対象の頂点集合に入る辺だけを含みます。したがって `prod_subtree_edge(v)` に `v` と親をつなぐ辺は入らず、`prod_outside_edge(v)` もその境界の辺を除きます。
- 根を `r` に変えても、対象になる集合が変わるだけです。可換なので積の順序は結果に影響しません。
- `ancestor_prod_*` の `a` は `v` の祖先（`a == v` も可）でなければなりません。この条件と添字の範囲は `assert` で検査します（`NDEBUG` では未検査）。
- `EulerTour_Monoid` の `prod_vertex(v)` は部分木の積ですが、この型の `prod_vertex(v)` は根からの積です。部分木は `prod_subtree_vertex(v)` を使います。
- `EulerTourSum<S = long long>` は和の群で、コンストラクタは同じです。別名として `subtree_sum_vertex/edge`（`prod_subtree_*` と同じ。引数は `(v)` と `(v, r)`）と `path_sum_vertex/edge`（`path_prod_*` と同じ）を持ちます。符号付き整数は内部の加減算を符号なしで行うため、途中で桁あふれしても結果が `S` に収まれば正しい値になります。浮動小数点数では誤差が入ります。
- `EulerTourXor<S = long long>` は XOR の群（`inv(x) = x`）で、`EulerTour_AbelianGroup` の別名です。操作名は `prod_*` のままです。

## アルゴリズム

値を入場順に並べ、2 本の Fenwick tree を持ちます。1 本は値そのもので、区間積が部分木の積になります（外側は左右 2 区間）。もう 1 本は入場位置に $x$、退場位置に $x^{-1}$ を置いた差分で、前置積が根からの積 $P$ になります。頂点 $x$ の値を $A(x)$、$w=\mathrm{lca}(u,v)$ とすると、経路の積は頂点なら $P(u)\,P(v)\,P(w)^{-2}\,A(w)$、辺なら $P(u)\,P(v)\,P(w)^{-2}$ です。
