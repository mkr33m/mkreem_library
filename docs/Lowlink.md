---
title: Lowlink
documentation_of: //Graph/Lowlink.hpp
---

## 概要

無向グラフの**橋**（取り除くと連結成分が増える辺）、**関節点**（取り除くと連結成分が増える頂点）、**二重辺連結成分**（橋を取り除いたときの連結成分）を求めます。橋以外の辺で結ばれた頂点を縮約し、二重辺連結成分を頂点、橋を辺とする森（橋の森）も作れます。

- 非連結、多重辺、自己ループを含むグラフを扱えます。
- 再帰を使わないので、鎖のように深いグラフでも安全です。
- [Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html) を渡して構築します。時間も空間も $O(N+M)$ です。

頂点二重連結成分（ブロック）の列挙は提供しません。関節点の判定だけです。C++17 以降で使えます。

## 使用例

三角形 `0-1-2` に橋 `2-3` が付き、`3` と `4` は二重辺、`4-5` が橋の、頂点 6 個のグラフです。

```cpp
#include <vector>
#include "Graph/Lowlink.hpp"

int main() {
    Graph<> g(6);
    g.add_edge(0, 1);   // 辺 id 0
    g.add_edge(1, 2);   // 辺 id 1
    g.add_edge(2, 0);   // 辺 id 2
    g.add_edge(2, 3);   // 辺 id 3
    g.add_edge(3, 4);   // 辺 id 4
    g.add_edge(4, 3);   // 辺 id 5（4 と 3 の多重辺）
    g.add_edge(4, 5);   // 辺 id 6

    Lowlink low(g);

    bool b3 = low.is_bridge(3);                        // true
    bool b4 = low.is_bridge(4);                        // false（多重辺は橋ではない）
    std::vector<int> bridges = low.bridge_ids();       // {3, 6}
    std::vector<int> cuts = low.articulation_points(); // {2, 3, 4}

    int k = low.component_count();                     // 3
    int c4 = low.component(4);                         // 1（頂点 3 と同じ成分）
    auto groups = low.two_edge_connected_components(); // {0, 1, 2}, {3, 4}, {5}
    Graph<int> forest = low.bridge_forest();           // 頂点 3、辺 2 本の木

    (void)b3; (void)b4; (void)bridges; (void)cuts; (void)k; (void)c4; (void)groups; (void)forest;
}
```

橋の森の辺 `i` は、元のグラフの辺 `bridge_ids()[i]` に対応します。たとえば `forest.edges()[i]` の両端の成分番号と、元の辺 `g.edges()[low.bridge_ids()[i]]` の両端の `low.component(...)` は、向きを問わず一致します。

## 操作早見表

頂点は $0$ 始まりです。辺の番号は `Graph` に追加した順の $0,1,\dots,M-1$ です。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `Lowlink(graph)` | `Graph<T>`（`T` は任意）から構築します。 | $O(N+M)$ |
| `is_bridge(id)` | 辺 `id` が橋かを返します。 | $O(1)$ |
| `is_articulation(v)` | 頂点 `v` が関節点かを返します。 | $O(1)$ |
| `bridge_ids()` | 橋の辺番号の `const` 参照を返します。 | $O(1)$ |
| `articulation_points()` | 関節点を頂点番号の昇順に並べた `const` 参照を返します。 | $O(1)$ |
| `component_count()` | 二重辺連結成分の個数を返します。 | $O(1)$ |
| `component(v)` | 頂点 `v` の成分番号（$0$ 以上 `component_count()` 未満）を返します。 | $O(1)$ |
| `component_ids()` | 全頂点の成分番号の `const` 参照を返します。 | $O(1)$ |
| `two_edge_connected_components()` | 成分ごとの頂点の一覧を返します。成分番号 `c` の頂点は `result[c]` に、頂点番号の昇順で入ります。 | $O(N)$ |
| `bridge_forest()` | 各成分を 1 頂点にし、橋を辺とする `Graph<int>`（重み $1$）を返します。 | $O(N)$ |
| `ord(v)` / `low(v)` | DFS の訪問順と lowlink の値を返します。 | $O(1)$ |

## 仕様と注意

- 重み付きの無向グラフも渡せます（重みは使いません）。
- **無向グラフ専用**です。`add_edge` と `read(m, weighted, false)` で作った辺だけを渡してください。`add_directed_edge` を含むグラフを渡しても、結果に意味はありません。
- **多重辺**: 同じ 2 頂点を結ぶ辺が複数あると、どれも橋になりません。辺は番号で区別するので、橋の判定は並行する辺を考慮した結果になります。
- **自己ループ**: 橋にも関節点にも影響しません。成分もそのままです。
- **橋の森**: 元のグラフの連結成分ごとに 1 本の木になるので、全体は森です。元が連結なら木です。頂点数は `component_count()`、辺数は `bridge_ids().size()` です。辺の向き（`from` / `to`）は保証しないので、無向辺として扱ってください。
- **順序**: `bridge_ids()` は DFS の訪問順で、辺番号の昇順とは限りません。成分番号の付け方も DFS に依存するので、番号の大小そのものには意味を持たせないでください。同じ成分かどうかだけを `component` の一致で判定します。
- **関節点**: 根は子の木が 2 個以上のときだけ、根以外は「子の lowlink が自分の訪問順以上」の子を持つときに関節点です。孤立点や次数 $1$ の頂点は関節点になりません。
- **範囲**: 頂点 `v` と辺 `id` の添字の範囲検査はありません。`graph.size()` と `graph.edge_count()` の範囲内で使ってください。
- 空のグラフ（頂点 $0$）も扱えます。この場合の成分数は $0$ です。

橋の判定は、DFS 木の辺 $(p,u)$ について $\mathrm{low}(u)>\mathrm{ord}(p)$ のとき橋、というよく知られた条件です。ここで $\mathrm{ord}(v)$ は訪問順、$\mathrm{low}(v)$ は $v$ の部分木から後退辺を高々 $1$ 本通って届く頂点の $\mathrm{ord}$ の最小値です。親から入ってきた辺だけを飛ばし、同じ頂点への別の辺は後退辺として扱うので、多重辺は橋になりません。

## Verify

- Library Checker Two-Edge-Connected Components: `two_edge_connected_components()` の出力形式そのままです（`tests/verify/graph_extensions/two_edge_connected_components.test.cpp`）。
- 回帰テスト: `tests/graph_extensions.cpp`（辺 1 本ずつの削除と頂点削除による全探索との比較、橋の森の辺の対応、$150000$ 頂点の鎖）。
