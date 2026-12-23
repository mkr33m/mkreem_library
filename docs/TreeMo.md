---
title: TreeMo
documentation_of: //Algorithm/TreeMo.hpp
---

## 概要

木上の 2 頂点を結ぶパスに対するクエリを、オフラインでまとめて処理します。頂点モードはパス上の頂点（両端を含む）、辺モードはパス上の辺を集計の対象にします。パス上の頂点（辺）を `add`・`del` で出し入れできる集計（和、個数、出現回数など）に使います。ID は登録順に $0$ から振られます。

木は [Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html) を `build()` したものを渡します。構築後の `TreeMo` は木を参照しないので、木を破棄しても使えます。頂点モードの LCA は、DFS の分岐点に対する [SparseTable](https://mkr33m.github.io/mkreem_library/DataStructure/SparseTable.hpp.html) で求めます。配列の区間なら [Mo](https://mkr33m.github.io/mkreem_library/Algorithm/Mo.hpp.html) です。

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
| `TreeMo(tree, add, del, mode)` | `mode` は `TreeMoMode::Vertex`（既定）か `Edge`。`add(x)`、`del(x)` は `int` を受け取る。 |
| `add_query(u, v)` | $u$ と $v$ を結ぶパスを登録。$u,v$ の順は問わず、$u=v$ も可。償却 $O(1)$。 |
| `reserve(q)` | クエリ数の領域を確保。 |
| `size()` / `empty()` | 登録数 / 空か。 |
| `clear()` | 登録済みのクエリを消す。木から作った情報は残る。 |
| `set_order(kind)` | `MoOrder` の指定。既定は `Auto`。 |
| `set_block_size(b)` | ブロック幅。$0$（既定）で自動。幅はオイラーツアー上の長さ $2N$ に対する値。 |
| `build()` | 処理順を計算する。`solve` が未構築なら内部で呼ぶ。 |
| `get_order()` | 処理順（クエリ ID の列）への参照。未構築なら内部で `build` する。 |
| `solve(output)` | 各クエリのパスが集計された状態で `output(id)` を呼ぶ。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。 |

`add(x)`、`del(x)` の `x` は、頂点モードでは頂点番号、辺モードでは [Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html) の辺 ID（`add_edge` の登録順、$0$ から）です。

## 制約・計算量・注意点

- 渡す `Tree` は `build()` 済みで、根から全頂点に到達できる木にしてください。到達できない頂点があるかどうかは検査しません。構築時に必要な情報を取り出すので、構築後に `tree` を破棄してもかまいません。頂点数 $0$ の木は `build()` なしで渡せますが、クエリは登録できません。
- 集計は空から始まり、`solve` の終了時にも空に戻ります。続けて何度でも実行できます。
- `add` と `del` を呼ぶ順序は規定しません。パスの順にも、オイラーツアーの順にもなるとは限らないので、順序に依存しない集計（和、個数、出現回数など）にしてください。同じ頂点（辺）が `add` されたまま重ねて `add` されることも、追加されていないものが `del` されることもありません。`output` が呼ばれる時点で追加されているのは、パス上のものだけです。
- 頂点モードで祖先関係にない 2 頂点を結ぶとき、LCA は区間に含まれないため、`output` の直前に `add(lca)`、直後に `del(lca)` を呼んで一時的に加えます。
- 辺モードで $u=v$ なら辺は空です。頂点モードで $u=v$ なら頂点 $u$ だけです。
- 設定できるのは処理順（`set_order`）とブロック幅だけで、`set_move_cost`、`set_start_from_first`、`get_move_count` は使えません。
- 頂点数 $N$ は $2N\le$ `INT_MAX` が必要で、クエリ数も `int` の範囲です。`assert` は、この条件と、`add_query` の両端の頂点番号が $0\le u,v<N$ であることを検査します（`NDEBUG` では無効）。構築時の深さの検査は、`build()` 済みなら行きがけ順の頂点について常に成り立つので、到達できない頂点の検出にはなりません。辺 ID は木に登録されたものをそのまま渡すので、別には検査しません。
- `solve_all` の戻り値の要素型は、`get()` の戻り値型に `std::decay_t` を適用した型（`std::decay_t<decltype(get())>`）です。既定構築またはムーブ代入のいずれかができない型は、一時的に `std::optional` を経由して格納します。

### 計算量

$N$ を頂点数、$Q$ をクエリ数、$L$ を子を持たない頂点（葉）の数、$H$ を根から最も深い頂点までの辺数（高さ）、$C$ を `add`・`del` 1 回の計算量とします。

- 構築は、頂点モードで $O(N+L\log (L+1))$ 時間・空間です。DFS の分岐点が $L-1$ 個あり、その表を SparseTable に載せるためです。辺モードは LCA が要らないので $O(N)$ です。
- `add_query` は償却 $O(1)$ です。
- 並べ替えは、$Q<4096$ の小さいときは比較ソートで $O(Q\log (Q+1))$、$Q\ge4096$ では固定長の基数ソートで $O(Q)$ です。`Auto` では標本の比較と局所探索の $O(Q)$ が加わります。順序の選び方は [Mo](https://mkr33m.github.io/mkreem_library/Algorithm/Mo.hpp.html) と共通です。
- オイラーツアーの長さ $2N$ 上で Mo を行うので、端の移動は自動幅で $O(N\sqrt Q+Q)$ 回です。
- 出入りが相殺される部分木は飛ばすので、端点の移動処理の中での `add`・`del` の呼び出しは、端の移動量以下です。端を 1 回動かすときのこの呼び出しは、DFS スタックの深さにあたる $O(H+1)$ 回に収まります。次の呼び出しは、これとは別に数えます。頂点モードで `output` 前後に行う LCA の `add`・`del`（各クエリで最大 2 回、計 $O(Q)$ 回）と、最後に集計を空へ戻す端点の移動（$O(H+1)$ 回）です。
- `Auto` の自動幅を使うとき、上の移動処理の呼び出しは全体で $O(\min(N\sqrt Q+Q,\,(H+1)Q))$ 回です。LCA と最後の片付けを足しても、この上界は変わりません。この回数に $C$ を掛けたものが集計部分の時間です。手動幅を指定したときは、この上界は保証しません。
- 根からの一本道でないとき、`solve` は最初に長さ $N$ の使用状況の表を $O(N)$ で初期化し、$O(N)$ の一時領域を使います。クエリが少なくても `solve` 1 回ごとに $O(N)$ かかります。`Auto` の自動幅のとき、並べ替えと `output` の処理を除く `solve` の時間は $O(N+\min(N\sqrt Q+Q,\,(H+1)Q)\,C)$ です。`output` は $Q$ 回呼ばれ、その時間は別に加わります。`solve_all` では、`get()` の時間と結果の格納（代入または `optional` への構築と最後の移動）の時間も、$Q$ 回分が加わります。
- 空間は、構築で $O(N+L\log (L+1))$（辺モードは $O(N)$）、クエリで $O(Q)$ です。
- 前処理を含めた全体には、構築、`add_query`、並べ替えの時間が加わります。
- $Q=0$ なら `solve` は何もしません。

### アルゴリズム

オイラーツアー（入りと出で各頂点が 2 回現れる列）上の区間を移動させ、現れるたびに追加と削除を切り替えます。区間内に 2 回現れる頂点は集計から外れ、パス上の頂点だけが残ります。辺モードでは、頂点の入りと出に親への辺を割り当てます。根には辺がありません。

頂点 $u$ の入りの位置を $\mathrm{in}(u)$、出の位置を $\mathrm{out}(u)$ とし、$\mathrm{in}(u)\le\mathrm{in}(v)$ になるよう $u,v$ を入れ替えます。クエリは次の区間に変換されます。

- $u$ が $v$ の祖先（$u=v$ を含む）: 頂点モードは $[\mathrm{in}(u),\mathrm{in}(v)+1)$、辺モードは $u$ の親辺を除いた $[\mathrm{in}(u)+1,\mathrm{in}(v)+1)$。
- それ以外: $[\mathrm{out}(u),\mathrm{in}(v)+1)$。頂点モードでは LCA が区間に残らないので、`output` の前後で LCA を追加・削除します。

頂点モードの LCA は、頂点を DFS 順に見て求めます。直前の頂点が親でない頂点（親の 2 番目以降の子）に来るたびに、その親の入りの位置を分岐点として記録します。祖先関係にない $u,v$ では、$u$ の訪問後から $v$ の訪問までに記録された分岐点のうち、最初に訪問された親が LCA です。この区間の最小値を SparseTable で $O(1)$ に取り出します。

区間 $[i,j)$ への端の移動では、ツアーの先頭 $i$ 個、$j$ 個を通過した直後の DFS スタック（根から現在地までの頂点）を使います。切り替えが奇数回になるのは、$i$ 側のスタックにあって出が $[i,j)$ に入る祖先と、$j$ 側のスタックにあって入りが $[i,j)$ に入る祖先だけです。入りと出が両方入る部分木は偶数回なので飛ばします。区間が入りだけ、または出だけのときは、位置を順に進めるだけです。

根が端にあるパスグラフ（高さが $N-1$）では、全クエリが祖先関係になり、頂点の深さが入りの位置と一致します。この場合は出を使わず、深さを座標とする通常の Mo として区間を動かします。
