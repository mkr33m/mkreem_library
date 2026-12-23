---
title: Tree Doubling
documentation_of: //Graph/TreeDoubling.hpp
---

## 概要

構築済みの根つき木 `Tree<T>` に対して、祖先方向のダブリングで次を $O(1+\log(D+1))$（$D$ は木の最大深さ）で求めます。

- $k$ 個上の祖先、LCA、2 頂点間の距離、パス上の $k$ 番目の頂点: `TreeDoubling<>`
- 祖先関係の判定: `is_ancestor`（$O(1)$）
- 頂点の値または辺の値のモノイド積（祖先方向、パス全体）: `TreeDoubling<S,op,e>`
- 重みの総和が $W$ 以下で最も上の祖先: `weighted_ancestor`
- 祖先方向の積が条件を満たす限界の祖先: `max_right_ancestor`

頂点の値と辺の値のどちらで集計するかは、コンストラクタで選びます。値の更新はできません（構築時に固定）。親の付け替えや値の更新が必要で、$k$ 個先の頂点や積だけでよい場合は、根の遷移先を $-1$ にした [DynamicFunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/DynamicFunctionalGraph.hpp.html)（[DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html)）を使えます。動的版にも向きのある `dist(u,v)`（$u$ から動いて $v$ に着くまでの回数）はありますが、任意の 2 頂点の無向木としての距離、LCA、パス全体の積には対応しません。

## 使用例

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "Graph/TreeDoubling.hpp"

std::string cat(std::string a, std::string b) { return a + b; }
std::string nothing() { return std::string(); }

int main() {
    // 0 を根とする木: 0-1 (重み 4), 1-2 (重み 7), 0-3 (重み 2)
    Tree<int> tree(4);
    tree.add_edge(0, 1, 4);
    tree.add_edge(1, 2, 7);
    tree.add_edge(0, 3, 2);
    tree.build();                                     // 先に build が必要

    TreeDoubling<> plain(tree);
    std::cout << plain.kth_ancestor(2, 2) << '\n';    // 0
    std::cout << plain.kth_ancestor(2, 3) << '\n';    // -1（深さを超える）
    std::cout << plain.lca(2, 3) << '\n';             // 0
    std::cout << plain.dist(2, 3) << '\n';            // 3
    std::cout << plain.weighted_dist(2, 3) << '\n';   // 13（7 + 4 + 2）
    std::cout << plain.is_ancestor(1, 2) << plain.is_ancestor(3, 2) << '\n';   // 10
    std::cout << plain.jump(2, 3, 2) << '\n';         // 0（パス 2,1,0,3 の 2 番目）
    std::cout << plain.jump(2, 3, 4) << '\n';         // -1（パスの長さを超える）
    std::cout << plain.weighted_ancestor(2, 10) << '\n';   // 1（距離 7 <= 10 < 11）

    std::vector<std::string> val{"a", "b", "c", "d"};
    using Agg = TreeDoubling<std::string, cat, nothing>;
    Agg vertices(tree, val);                          // 頂点の値
    std::cout << vertices.path_prod(2, 3) << '\n';    // cbad（頂点 2,1,0,3）
    std::cout << vertices.ancestor_prod(2, 3) << '\n';  // cba（根を含む 3 頂点）
    auto limited = [](const std::string& s) { return s.size() <= 1; };
    std::cout << vertices.max_right_ancestor(2, limited) << '\n';   // 1（"c" までなら成り立つ）

    const auto edges = Agg::from_edges(tree, val);    // 辺の値: val[v] は v と親の間の辺
    std::cout << edges.path_prod(2, 3) << '\n';       // cbd（辺 2-1, 1-0, 0-3 のうち val[2], val[1], val[3]）
}
```

出力は 0, -1, 0, 3, 13, `10`, 0, -1, 1, cbad, cba, 1, cbd の順です。辺の値では `val[v]` が「$v$ とその親を結ぶ辺」の値です。`val[0]`（根）は使われません。

## 構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr, class T = int>
class TreeDoubling;

explicit TreeDoubling(const Tree<T>& tree);                              // S = void
TreeDoubling(const Tree<T>& tree, const std::vector<S>& V);              // 頂点の値
static TreeDoubling from_edges(const Tree<T>& tree, const std::vector<S>& V);   // 辺の値（上りも下りも V）
static TreeDoubling from_edges(const Tree<T>& tree, const std::vector<S>& up,
                               const std::vector<S>& down);                      // 辺の値（方向別）
```

- `T` は `Tree<T>` の重みの型です。`Tree<long long>` に対しては `TreeDoubling<void, nullptr, nullptr, long long>`、モノイド版では `TreeDoubling<S, op, e, long long>` と書きます（既定は `int`）。
- `tree.build()` を先に呼びます。根から到達できない頂点があると `std::invalid_argument` です。
- 辺の値では `up[v]` が $v\to$ 親、`down[v]` が親 $\to v$ の値です。根の値は使われません。値配列の長さが頂点数と異なると `std::invalid_argument` です。`op` は結合的で、`e()` が単位元です。交換法則は不要で、`S` は既定構築できなくても構いません。
- 辺の重みを使う操作（`weighted_dist`, `weighted_ancestor`）は、`Tree` の辺の重みを使います。`add_edge` で重みを省略すると 1 です。

## 操作

頂点が範囲外なら `std::out_of_range` です。

| 操作 | 意味 |
| --- | --- |
| `size()`, `depth(v)` | 頂点数、根からの辺数 |
| `kth_ancestor(v,k)`, `to(v,k)`, `jump(v,k)` | $k$ 個上の祖先。深さを超えると $-1$ |
| `lca(u,v)` | 最小共通祖先 |
| `is_ancestor(u,v)` | $u$ が $v$ の祖先か（$u=v$ も真） |
| `dist(u,v)`, `weighted_dist(u,v)` | 辺数、重み付き距離（型は `T`） |
| `jump(u,v,k)` | $u$ から $v$ へのパス上の $k$ 番目の頂点（$k=0$ が $u$）。パスの長さを超えると $-1$ |
| `ancestor_prod(v,k)` | $v$ から祖先方向に $k$ 個の値の積 |
| `ancestor_prod(v,l,r)` | 祖先方向の半開区間 $[l,r)$ の積 |
| `ancestor_jump(v,k)` | `pair(k 個上の頂点, その積)` |
| `path_prod(u,v)` | $u$ から $v$ へのパス全体の積 |
| `max_right(v,pred)` | 祖先方向の積が `pred` を満たす最大の個数 |
| `max_right_ancestor(v,pred)` | その個数だけ上がった頂点 |
| `weighted_ancestor(v,budget)` | $v$ からの重み付き距離が `budget` 以下で最も上の祖先 |

積と `max_right` 系は、モノイド版のみです。

### 積の範囲

- 祖先方向の積は、$v$ から順に値を結合します。頂点の値では最大 $\mathrm{depth}(v)+1$ 個（根を含む）、辺の値では最大 $\mathrm{depth}(v)$ 個です。超えると `std::out_of_range` です。`ancestor_prod(v,l,r)` は $l>r$ も `std::out_of_range` です。
- `path_prod(u,v)` は、頂点の値では $u$ と $v$ を含み、LCA の値を 1 回だけ使います。辺の値では $u$ から LCA まで `up`、LCA から $v$ まで `down` の値を使います。例の `path_prod(2,3)` は頂点では "cbad"、辺では $2\to1$, $1\to0$ の `up`（"c", "b"）の後に $0\to3$ の `down`（"d"）で "cbd" です。
- 非可換でも、$u$ から $v$ への向きで結合されます。

### 述語探索

`max_right(v,pred)` は、`pred(e())` が真で、個数を増やすと真から偽へ変わる述語（単調）を渡します（`pred(e())` が偽なら `std::invalid_argument`）。単調でない述語では、結果は意味を持ちません。戻り値は $0..\mathrm{depth}(v)$ の範囲です。根を超えて上がらず、行き先の祖先自身の値は積に含まれません（頂点の値で $k$ 個の積とは、$v$ からその $k$ 個上の祖先の手前までの値）。

`weighted_ancestor(v,budget)` は、辺の重みがすべて 0 以上で `budget` も 0 以上のときだけ使えます。そうでなければ `std::invalid_argument` です。$v$ 自身も候補で、動けないなら $v$ を返します。

### 注意

- 回数の引数は `uint64_t` です。負の `int` を渡すと大きな値に変換されます。`kth_ancestor` では $-1$ が返りますが、`ancestor_prod` では `std::out_of_range` です。
- モノイド版の内部は、祖先表 `next` と上り方向の値表 `db`（内部の `Doubling`）、および下り方向の値表 `down` です。`next` は 1 つで、値表だけが 2 つなので、全メモリが `Doubling` の 2 倍になるわけではありません。非モノイド版は `next` だけです。
- 表の段数は最大深さ $D$ で決まり、頂点数には依存しません。移動だけの版と辺の値では $\max(1,\lceil\log_2(D+1)\rceil)$ 段、頂点の値では根を含めて $D+1$ 個まで積を取るので $\max(1,\lceil\log_2(D+2)\rceil)$ 段です。パス状の木ほど段数が増えます。中心が根の星（$D=1$）では、移動と辺の値は 1 段、頂点の値は 2 段です。
- `ancestor_jump(v,k)` は頂点の値で $k=\mathrm{depth}(v)+1$（祖先の頂点積が $\mathrm{depth}(v)+1$ 個）のとき、行き先が $-1$ になります。このとき積は根までのすべての頂点の値です。辺の値では $k\le\mathrm{depth}(v)$ なので行き先は常に実在する頂点です。
- 値の積が長くなる型（`long long` の和など）では、符号付きオーバーフローは値次第で起こりえます（必ず起こるわけではありません）。`unsigned` 型の加算は数学上の和ではなく $2^w$ を法とする剰余です。

## 計算量

$N\ge1$ とし、木の最大深さを $D$（$0\le D<N$）とします。演算とコピーは定数時間で、例外を投げないものとします。

| 操作 | 時間 |
| --- | --- |
| 構築（時間・空間） | $O(N(1+\log(D+1)))$。モノイド版は値の表が 2 つ |
| `size()`, `depth(v)`, `is_ancestor(u,v)` | $O(1)$ |
| `kth_ancestor`, `ancestor_prod`, `ancestor_jump`, `max_right` 系 | $O(1+\log(D+1))$ |
| `lca`, `dist`, `weighted_dist`, `jump(u,v,k)`, `path_prod` | $O(1+\log(D+1))$ |
| `weighted_ancestor` | $O(1+\log(D+1))$ |

- `is_ancestor` は、`Tree` が持つ DFS 順の部分木の区間で判定するので表を使いません。
- $N=1$ や $D=0$ でも 1 段は持つので、構築は $N$ に比例します。
- 空の木（$N=0$）は別扱いで、この型の構築は $O(1)$、頂点がないのでどの問い合わせも `std::out_of_range` です。

## 検証

`jump(u,v,k)` は Library Checker の [Jump on Tree](https://judge.yosupo.jp/problem/jump_on_tree) で検証しています（`tests/verify/doubling/jump_on_tree.test.cpp`）。ランダムな木での全操作の照合は `tests/doubling.cpp`、最大深さ付近の境界は `tests/doubling_static_fast.cpp` にあります。
