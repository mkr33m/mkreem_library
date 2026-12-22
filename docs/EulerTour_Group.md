---
title: EulerTour_Group
documentation_of: //Graph/EulerTour_Group.hpp
---

## 概要

頂点や辺の値を一点更新しながら、群の積を求めます。演算は非可換でかまいません。根（または祖先）から頂点までの積と、2 頂点 `u`, `v` を結ぶ経路を `u` から `v` へたどった積を $O(\log N)$ で取得できます。置換や可逆なアフィン写像の合成などに使えます。部分木の積は扱えません。演算が可換なら部分木も扱える [`EulerTour_AbelianGroup`](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_AbelianGroup.hpp.html)、逆元がなければ [`EulerTour_Monoid`](https://mkr33m.github.io/mkreem_library/Graph/EulerTour_Monoid.hpp.html) を使います。`lca`, `jump` などの木の情報は [`EulerTourIndex`](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html) から継承しています。

## 使用例

```cpp
#include "Graph/EulerTour_Group.hpp"
#include <iostream>
#include <utility>
#include <vector>

using F = std::pair<int, int>;  // x -> a * x + b（a は 1 か -1）
F compose(F f, F g) { return {f.first * g.first, g.first * f.second + g.second}; }  // f の後に g
F one() { return {1, 0}; }
F inverse(F f) { return {f.first, -f.first * f.second}; }

int main() {
    Tree<> tree(4);
    tree.add_edge(0, 1);  // 辺 ID 0
    tree.add_edge(1, 2);  // 辺 ID 1
    tree.add_edge(1, 3);  // 辺 ID 2
    std::vector<F> values = { {1, 1}, {-1, 0}, {1, 10}, {-1, 5} };  // 頂点 0..3 の値
    EulerTour_Group<F, compose, one, inverse> tour(tree, values);   // 辺の値は one() から始まる

    auto show = [](F f) { std::cout << f.first << ' ' << f.second << '\n'; };
    show(tour.prod_vertex(2));          // -1 9。頂点 0, 1, 2 の順に合成
    show(tour.path_prod_vertex(2, 3));  // 1 15。頂点 2, 1, 3 の順
    show(tour.path_prod_vertex(3, 2));  // 1 5。向きを変えると結果も変わる
    tour.set_vertex(1, one());
    show(tour.path_prod_vertex(2, 3));  // -1 -5
}
```

## 操作

| 操作 | 意味 | 時間 |
|---|---|---|
| `EulerTour_Group<S, op, e, inv> t(tree, vertex_values, edge_values)` | 構築。後ろの 2 引数は省略できます | $O(N)$ |
| `get_vertex(v)`, `get_edge(i)` | 現在の値 | $O(1)$ |
| `set_vertex(v, x)`, `set_edge(i, x)` | 値を `x` に置き換える | $O(\log N)$ |
| `add_vertex(v, x)`, `add_edge(i, x)` | 値を `op(old, x)` に置き換える | $O(\log N)$ |
| `prod_vertex(v)`, `prod_edge(v)` | 根から `v` までの積。根側が先 | $O(\log N)$ |
| `ancestor_prod_vertex(a, v)`, `ancestor_prod_edge(a, v)` | 祖先 `a` から `v` までの積。`a` 側が先 | $O(\log N)$ |
| `path_prod_vertex(u, v)`, `path_prod_edge(u, v)` | `u` から `v` への経路の積。`u` 側が先。`u == v` の辺は `e()` | $O(\log N)$（初回のみ準備 $O(N)$） |
| `prepare_path_vertex()`, `prepare_path_edge()` | 経路積の準備を先に済ませる | $O(N)$ |

## 仕様と注意

- `op`, `e`, `inv` は `S (*)(S, S)`, `S (*)()`, `S (*)(S)` の形の関数を、関数名で渡します（引数は値渡し）。`op` は結合的、`e()` は単位元、`inv(x)` は `x` の逆元とします。交換法則は不要です。
- `tree` は頂点数 $N\ge1$ の連結な木で、`build()` は不要です。構築時にだけ読み、保持しません。根は `tree.get_root()`、辺 ID は `add_edge` の呼び出し順です。非連結、閉路、多重辺などで木でない場合や、配列の長さが違う場合は `std::invalid_argument` を投げます。空間は $O(N)$ です。
- `vertex_values` は長さ $N$ で頂点番号順、`edge_values` は長さ $N-1$ で辺 ID 順です。省略すると頂点は `e()`、辺は `S` を `tree` の重みの型 `W` から構築できればその重み、できなければ `e()` から始まります。`Tree<>` の重みは省略時 1 なので、`S` が整数型なら辺の初期値は 1 です。
- 辺は子側の頂点に結びつきます。`prod_edge(v)`, `ancestor_prod_edge(a, v)` の `v` は頂点番号で、辺 ID を取るのは `get_edge`, `set_edge`, `add_edge` だけです。辺の値は上りでも下りでもそのまま掛け、逆元にはしません。頂点の積は端点を含みます。
- `path_prod_*` は逆順の積を使うため、頂点・辺それぞれ初回の呼び出し（または `prepare_path_*`）で $O(N)$ の準備をします。準備後の `set_*`, `add_*` は順方向と逆方向を同時に更新するので、`op` の呼び出しが約 2 倍になります。`prod_*` と `ancestor_prod_*` だけなら、準備も追加の更新も要りません。準備は `const` 関数の中で行われるため、複数スレッドから初回を同時に呼ばないでください。
- `ancestor_prod_*` の `a` は `v` の祖先（`a == v` も可）でなければなりません。この条件と添字の範囲は `assert` で検査します（`NDEBUG` では未検査）。
- `EulerTour_Monoid` の `prod_vertex(v)` は部分木の積ですが、この型の `prod_vertex(v)` は根からの積です。

## アルゴリズム

各頂点（辺）の値 $x$ を入場イベントに、$x^{-1}$ を退場イベントに置いた長さ $2N$ の列を、積を持つセグメント木に載せます。完全な部分木のイベントの積は $x\cdots x^{-1}$ が打ち消し合って単位元になるので、`v` の入場までの前置積には根から `v` までの積だけが残ります。逆順に読んでも完全な部分木は単位元なので、経路は LCA を境に、`u` から上る側を逆順の積、下る側を順方向の積で求めて連結します。更新は入場と退場の 2 つの葉を同時に書き換え、2 つの葉の経路が合流した所で打ち切ります。
