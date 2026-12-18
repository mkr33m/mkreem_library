---
title: TreeMo
documentation_of: //Algorithm/TreeMo.hpp
---

## 概要

木上の 2 頂点を結ぶパスに対するクエリを、オフラインでまとめて処理します。頂点モードはパス上の頂点（両端を含む）、辺モードはパス上の辺を集計の対象にします。ID は登録順に $0$ から振られます。

木は [Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html) を `build()` したものを渡します。内部で [LCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) を使います。配列の区間なら [Mo](https://mkr33m.github.io/mkreem_library/Algorithm/Mo.hpp.html) です。

頂点は 0-indexed です。

## 使用例

```cpp
#include <cassert>
#include <vector>
#include "Algorithm/TreeMo.hpp"

int main() {
    // 辺 ID は add_edge の登録順に 0, 1, 2, 3。
    Tree<int> tree(5);
    tree.add_edge(0, 1, 5);  // ID 0
    tree.add_edge(0, 2, 6);  // ID 1
    tree.add_edge(1, 3, 7);  // ID 2
    tree.add_edge(1, 4, 8);  // ID 3
    tree.build();

    // 頂点モード（既定）: パス上の頂点の値の和。
    std::vector<int> value{10, 20, 30, 40, 50};
    int vertex_sum = 0;
    TreeMo vertex(tree,
                  [&](int v) { vertex_sum += value[v]; },
                  [&](int v) { vertex_sum -= value[v]; });
    vertex.add_query(3, 4);  // 3-1-4: 40 + 20 + 50
    vertex.add_query(3, 2);  // 3-1-0-2: 40 + 20 + 10 + 30
    vertex.add_query(2, 2);  // 同じ頂点: 30
    vertex.add_query(0, 3);  // 0-1-3: 10 + 20 + 40
    assert(vertex.solve_all([&] { return vertex_sum; }) == (std::vector<int>{110, 100, 30, 70}));
    assert(vertex_sum == 0);  // 終了時は空に戻る。

    // 辺モード: パス上の辺の重みの和。コールバックには辺 ID が渡る。
    std::vector<int> weight{5, 6, 7, 8};
    int edge_sum = 0;
    TreeMo edge(tree,
                [&](int id) { edge_sum += weight[id]; },
                [&](int id) { edge_sum -= weight[id]; },
                TreeMoMode::Edge);
    edge.add_query(3, 4);  // 辺 2, 3
    edge.add_query(3, 2);  // 辺 2, 0, 1
    edge.add_query(2, 2);  // 辺なし
    edge.add_query(0, 3);  // 辺 0, 2
    assert(edge.solve_all([&] { return edge_sum; }) == (std::vector<int>{15, 18, 0, 12}));
    assert(edge_sum == 0);
}
```

## API 早見表

| 操作 | 内容 |
| --- | --- |
| `TreeMo(tree, add, del, mode)` | `mode` は `TreeMoMode::Vertex`（既定）か `Edge`。`add(x)`、`del(x)`。 |
| `add_query(u, v)` | $u$ と $v$ を結ぶパスを登録。$u,v$ の順は問わず、$u=v$ も可。 |
| `reserve(q)` | クエリ数の領域を確保。 |
| `size()` / `empty()` | 登録数 / 空か。 |
| `clear()` | 登録済みのクエリを消す。 |
| `set_order(kind)` | `MoOrder` の指定。既定は `Auto`。 |
| `set_block_size(b)` | ブロック幅。$0$（既定）で自動。幅はオイラーツアー上の長さ $2N$ に対する値。 |
| `build()` | 処理順を計算する。 |
| `get_order()` | `build` 済みの処理順（クエリ ID の列）への参照。 |
| `solve(output)` | 各クエリのパスが集計された状態で `output(id)` を呼ぶ。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。 |

`add(x)`、`del(x)` の `x` は、頂点モードでは頂点番号、辺モードでは [Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html) の辺 ID（`add_edge` の登録順、$0$ から）です。

## 制約・計算量・注意点

- 渡す `Tree` は `build()` 済みで、`TreeMo` の生存中は参照先を保持してください。構築後に木を変更しないでください。
- 集計は空から始まり、`solve` の終了時にも空に戻ります。続けて何度でも実行できます。
- 追加と削除はパスの順序と無関係に、オイラーツアーの順で起こります。順序に依存しない集計（和、個数、出現回数など）にしてください。同じ頂点（辺）が `add` されたまま重ねて `add` されることはありません。
- 頂点モードで祖先関係にない 2 頂点を結ぶとき、LCA は区間に含まれないため、`output` の直前に `add(lca)`、直後に `del(lca)` を呼んで一時的に加えます。
- 辺モードで $u=v$ なら辺は空です。頂点モードで $u=v$ なら頂点 $u$ だけです。
- 設定できるのは処理順（`set_order`）とブロック幅だけで、`set_move_cost` や `get_move_count` は使えません。
- 頂点数 $N$ は $2N\le$ `INT_MAX` が必要です。`assert` は、この条件、各頂点の深さが $0$ 以上であること、`add_query` の両端の頂点番号が $0\le u,v<N$ であることを検査します（`NDEBUG` では無効）。辺 ID は木に登録されたものをそのまま渡すので、別には検査しません。
- `solve_all` の戻り値の要素型は、`get()` の戻り値型から参照と最上位の `const`・`volatile` を除いた型（`std::decay_t<decltype(get())>`）です。既定構築と代入ができない型は一時的に `std::optional` を使います。

### 計算量

$Q$ をクエリ数、$C$ を `add`・`del` 1 回の計算量とします。

- 構築は LCA を含めて $O(N\log (N+1))$ 時間・空間です。
- `add_query` は LCA の計算で $O(\log (N+1))$ です。
- オイラーツアーの長さ $2N$ 上で Mo を行うので、端の移動は自動幅で $O(N\sqrt Q+Q)$ 回です。集計部分（`add`・`del` の呼び出し）の時間は $O((N\sqrt Q+Q)\,C)$ です。前処理を含めた全体には、構築と `add_query` の LCA、並べ替えの時間が加わります。
- 並べ替えは、$Q<4096$ の小さいときは比較ソートで $O(Q\log (Q+1))$、$Q\ge4096$ では固定長の基数ソートで $O(Q)$ です。
- $Q=0$ なら `solve` は何もしません。

### アルゴリズム

オイラーツアー（入りと出で各頂点が 2 回現れる列）上の区間を移動させ、現れるたびに追加と削除を切り替えます。区間内に 2 回現れる頂点は集計から外れ、パス上の頂点だけが残ります。辺モードでは、頂点の入りと出に親への辺を割り当てます。
