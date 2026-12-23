---
title: CentroidDecomposition
documentation_of: //Graph/CentroidDecomposition.hpp
---

## 概要

無向の木の重心分解です。木の重心を取り除いて残った各成分を再帰的に分解し、できた「分解木」（各成分の重心が親、取り除いた後の成分の重心が子）を保持します。分解木の深さは高々 $\lfloor\log_2 N\rfloor$ なので、「頂点 `v` から距離 $d$ の頂点について」「`v` を通るパスについて」といった問いを、`v` の重心祖先 $O(\log N)$ 個を順に見るだけで処理できます。

- 重心祖先を `v` から根へ順にたどる: `for_each_ancestor(v, visit)`。`visit` は重心 `c`、元の木での `v` と `c` の距離、`v` が属する枝を表す `c` の子の重心を受け取ります。
- 重心 `c` を取り除いてできる成分ごとに処理する: `for_each_branch(c, visit)`。各成分は `order()` 上の連続した区間で得られます。
- 2 頂点の距離: `distance(u, v)`。

`Tree<W>`（[Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html)）から構築します。`tree.build()` は不要で、`Tree` の根は使いません。辺の重みは `W` 型の距離として足し合わせます。C++17 以降で使えます。

選び方の目安です。

- パス上の値の更新と集計: [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html)（HL 分解）
- 指定した少数の頂点だけを残した木: [VirtualTree](https://mkr33m.github.io/mkreem_library/Graph/VirtualTree.hpp.html)

## 使用例

```cpp
#include <algorithm>
#include <climits>
#include <iostream>
#include <vector>
#include "Graph/CentroidDecomposition.hpp"

int main() {
    Tree<> tree(7);  // 0 - 1 - 2 - 3 - 4 - 5 - 6 のパス。tree.build() は不要。
    for (int i = 0; i < 6; ++i) tree.add_edge(i, i + 1);
    CentroidDecomposition cd(tree);

    std::cout << cd.root() << '\n';  // 3
    for (int c : cd.order()) std::cout << c << ' ';  // 3 1 0 2 5 4 6
    std::cout << '\n';
    std::cout << cd.parent(0) << ' ' << cd.depth(0) << '\n';  // 1 2
    std::cout << cd.lca(0, 2) << ' ' << cd.distance(0, 6) << '\n';  // 1 6

    // 頂点 0 の重心祖先を、自身から根へ順に (重心, 距離, 0 側の子の重心) で受け取る
    cd.for_each_ancestor(0, [](int c, int d, int child) {
        std::cout << c << ' ' << d << ' ' << child << '\n';  // 0 0 -1、1 1 0、3 3 1
    });

    // 印を付けた頂点のうち、最も近いものまでの距離（辺の重みは非負）。best[c] は c の成分内の印付き頂点までの最短距離。
    std::vector<int> best(7, INT_MAX);
    auto mark = [&](int v) {
        cd.for_each_ancestor(v, [&](int c, int d, int) { best[c] = std::min(best[c], d); });
    };
    auto nearest = [&](int v) {
        int ans = INT_MAX;
        cd.for_each_ancestor(v, [&](int c, int d, int) {
            if (best[c] != INT_MAX) ans = std::min(ans, best[c] + d);
        });
        return ans;
    };
    mark(0);
    mark(6);
    std::cout << nearest(2) << ' ' << nearest(4) << '\n';  // 2 2
}
```

距離の計算自体は負の辺でも使えます。ただし、上の「最も近い印付き頂点」の例は、辺の重みが非負であることと、`INT_MAX` の番兵に加算してオーバーフローしないこと（例では `best[c] != INT_MAX` を確認してから足しています）を前提にしています。

## 操作

`v`, `u`, `c` は頂点番号 $0\le v<N$ です。分解木の頂点も元の木の頂点番号で表し、各頂点がちょうど 1 回、重心になります。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `CentroidDecomposition(tree, with_distances = true)` | `Tree<W>` から構築する。`with_distances` が偽なら距離表を作らない | $O(N\log N)$ |
| `size()`, `root()` | 頂点数 $N$、分解木の根（最初の重心）。$N=0$ の `root()` は $-1$ | $O(1)$ |
| `parent(c)`, `depth(c)` | 分解木での親（根は $-1$）、深さ（根は $0$） | $O(1)$ |
| `component_size(c)` | `c` が重心に選ばれたときの成分の頂点数（分解木で `c` を根とする部分木の頂点数） | $O(1)$ |
| `order()`, `vertex_at(i)` | 分解木の行きがけ順の頂点列（`const std::vector<int>&`）と、その `i` 番目 | $O(1)$ |
| `component_range(c)` | `c` の成分が `order()` で占める半開区間 `{first, last}`。`vertex_at(first) == c` で、`last - first == component_size(c)` | $O(1)$ |
| `for_each_branch(c, visit)` | `c` を取り除いてできる成分ごとに `visit(child, l, r)` を呼ぶ。`child` はその成分の重心（`parent(child) == c`）、`[l, r)` は `component_range(child)` | 枝の数 + `visit` |
| `has_distances()` | 距離表があるか | $O(1)$ |
| `for_each_ancestor(v, visit)` | `v` 自身から根へ順に `visit(c, d, child)` を呼ぶ。最初は `(v, 0, -1)`。`d` は元の木での `v` と `c` の距離、`child` は `c` の子のうち `v` を含む成分の重心（`v` 自身のときは $-1$）。距離表が必要 | $O(\log N)$ + `visit` |
| `distance_to_ancestor(v, c)` | `c` が分解木で `v` の祖先（`v` 自身も含む）のとき、元の木での距離。距離表が必要 | $O(1)$ |
| `lca(u, v)` | 分解木での最近共通祖先。元の木の `u`–`v` パス上の頂点になる | $O(\log N)$ |
| `distance(u, v)` | 元の木での `u`, `v` の距離（重みの和）。距離表が必要 | $O(\log N)$ |

`visit` の戻り値は使いません。`d` と `distance_*` の型は `W` です（`Tree<>` なら `int`）。

## 仕様と注意

- 入力は $N-1$ 本の辺からなる連結な無向木（`add_edge` だけで作った木）です。$N=0$ は空の分解として構築できます。`add_directed_edge` を使った木、辺の本数が $N-1$ でない木、閉路（自己ループ・多重辺を含む）や非連結の木は、`std::invalid_argument` を投げます。
- 重心が 2 つある成分では、どちらかを選びます（どちらかは仕様としません）。分解は `with_distances` の有無によらず同じで、`order()` も一致します。
- **枝**は、重心 `c` を取り除いて残る成分のうち、`c` の隣接頂点を 1 つ含むものです。`for_each_branch` は `c` の隣接リストの順に枝を渡し、区間は `order()` で `c` の次から隙間なく並びます。同じ枝の 2 頂点を結ぶパスは `c` を通らず、異なる枝の 2 頂点を結ぶパスは `c` を通ります。各枝の大きさは `component_size(c) / 2` 以下です。
- `for_each_ancestor` の `child` が表す枝に `v` が属します。「`c` を通るパスの数え上げ」で同じ枝の寄与を引くときに使います。たとえば距離が $[l, r)$ の頂点の値の和は、各重心祖先 `c` で「`c` の成分全体で、`c` からの距離が $[l-d, r-d)$ の和」から「`child` の成分で、`c` からの距離が $[l-d, r-d)$ の和」を引いて足し合わせます。前者は重心ごとに、後者は `for_each_branch` と `distance_to_ancestor` で枝ごとに距離別の表を作って持ちます。
- **距離表**: `with_distances` が真なら、深さごとに長さ $N$ の `W` の表を持ちます（行数は分解木の高さ以下で、高々 $\lfloor\log_2 N\rfloor$）。領域は $O(N\log N)$ です。偽なら $O(N)$ で、`for_each_ancestor`, `distance_to_ancestor`, `distance` は使えません（`assert` で検査し、`NDEBUG` では未定義動作です）。構造だけが必要な問題（`order()`, `component_range`, `for_each_branch`, `parent`, `lca` など）では偽にして領域を省けます。
- 辺の重みは `Tree` の `cost` を `W` の加算で足すだけで、負の辺も使えます。オーバーフローは検査しないので、`W` は距離の値（負値を含む）と途中の和がすべて収まる型にしてください（辺の重みが `long long` の木なら `Tree<long long>`）。
- 構築の再帰は重心を取り除いた後の成分にだけ入るので、深さは分解木の高さ（$O(\log N)$）です。パスのような深い木でも構築できます。時間は、各深さで成分の大きさの合計が $N$ 以下なので $O(N\log N)$ です。
- 範囲外の頂点番号は `assert` で検査します（`NDEBUG` を定義すると検査しません）。`distance_to_ancestor(v, c)` に `c` が `v` の分解木の祖先でない頂点を渡すのも `assert` の対象です。

## Verify

- Library Checker「Vertex Add Range Contour Sum on Tree」: 重心ごとの距離別 Fenwick 木 `total[c]` と、枝ごとの `part[child]` を持ち、`for_each_ancestor` で更新と問い合わせを行います（`tests/verify/tree_features/vertex_add_range_contour_sum_on_tree.test.cpp`）。
- 回帰テスト: `tests/tree_features.cpp`（全点対の距離、枝の区間と「`c` を通るか」の判定、距離表の有無での `order()` の一致、無向木でない入力、長さ $2\times10^5$ のパスでの深さ 17 以下）。
