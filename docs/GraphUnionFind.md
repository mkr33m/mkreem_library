---
title: GraphUnionFind
documentation_of: //DataStructure/GraphUnionFind.hpp
---

## 概要

無向グラフに辺を 1 本ずつ足しながら、連結成分（以下、成分）ごとの辺数と閉路階数、全体が森か、木の個数を求める Union-Find です。辺は `add_edge(u, v)` で足し、成分ごとの照会は頂点 `v` を渡す `edge_count(v)`、`cycle_rank(v)`、`is_tree(v)`、`is_unicyclic(v)` で行います。「閉路ができたか」「各成分で辺数と頂点数が等しいか」「木がいくつあるか」といった判定に使います。頂点は 0-indexed で、頂点数は構築時に決めます。

自己ループも多重辺も 1 本ずつ数えます。`add_edge` は別の成分をつないだときだけ `true` を返し、同じ成分の中の辺（閉路を作る辺、自己ループ、多重辺）では `false` を返します。`false` でも辺は追加されます。

| 目的 | 使うもの |
| --- | --- |
| 辺を足し、別の成分をつないだか、閉路を作ったかを知る | `add_edge(u, v)` の戻り値。`true` なら別の成分をつないだ、`false` なら閉路を作った |
| 全体に閉路があるか、閉路を作った辺の本数 | `is_forest()`、`cycle_rank()` |
| 木の成分の個数、閉路をもつ成分の個数 | `tree_component_count()`、`component_count() - tree_component_count()` |
| 全体が 1 本の木か | `component_count() == 1 && is_forest()` |
| 頂点 `v` の成分の辺数、閉路階数 | `edge_count(v)`、`cycle_rank(v)` |
| 頂点 `v` の成分が木か、閉路がちょうど 1 つか | `is_tree(v)`、`is_unicyclic(v)` |
| 連結性、成分のサイズ・個数、成分の一覧 | `same`、`size`、`component_count`、`groups` など。[UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) と同じ |
| 二部グラフか、2 彩色 | [BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html) |
| 成分ごとの和・最小値など | [UnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFindWithData.hpp.html)。頂点の値も更新するなら [UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) |

### 用語

- **閉路階数**（サイクロマティック数とも呼ばれます）: 成分では「辺数 $-$ 頂点数 $+1$」です。成分を木にするために取り除く辺の最小本数で、全域木を 1 つ選んだとき、その木に含まれない辺の本数に等しくなります（三角形なら全域木は 3 通りあり、どれを選んでも含まれない辺は 1 本です）。木なら $0$、閉路がちょうど 1 つなら $1$ です。自己ループと多重辺も 1 本ずつ数えるので、自己ループだけの頂点も、2 本の辺でつながった 2 頂点も、閉路階数は $1$ です。
- **全体の閉路階数**（`cycle_rank()`）: 辺数 $-$ 頂点数 $+$ 成分数です。成分ごとの閉路階数の和で、これまでに `false` を返した `add_edge` の回数に等しくなります。
- **木**: 閉路階数が $0$ の成分です。孤立頂点（頂点 1 個、辺 0 本）も木です。`tree_component_count()` は木の成分の個数で、構築直後は頂点数に等しくなります。
- **森**: すべての成分が木のグラフです（`is_forest()`）。`cycle_rank() == 0` と同じ意味です。
- **閉路がちょうど 1 つ**（`is_unicyclic(v)`）: 成分の閉路階数が $1$、つまり辺数と頂点数が等しいことです。

## 使用例

C++17 以降でコンパイルします。三角形、自己ループ、多重辺、孤立頂点を含むグラフです。

```cpp
#include "DataStructure/GraphUnionFind.hpp"
#include <iostream>

int main() {
    std::cout << std::boolalpha;
    GraphUnionFind g(7);   // 頂点 0..6、辺なし

    g.add_edge(0, 1);      // true。別の成分をつなぐ
    g.add_edge(1, 2);      // true
    g.add_edge(2, 0);      // false。同じ成分の辺で三角形ができる。辺は追加される
    g.add_edge(3, 3);      // false。自己ループ
    g.add_edge(4, 5);      // true
    g.add_edge(5, 4);      // false。多重辺。これも 1 本と数える

    std::cout << "edges=" << g.edge_count() << " components=" << g.component_count()
              << " trees=" << g.tree_component_count() << " cycle_rank=" << g.cycle_rank()
              << " forest=" << g.is_forest() << '\n';
    for (int r : g.roots())  // 各成分の代表元 r を通して成分を調べる
        std::cout << r << ": size=" << g.size(r) << " edges=" << g.edge_count(r)
                  << " cycle_rank=" << g.cycle_rank(r) << " tree=" << g.is_tree(r)
                  << " unicyclic=" << g.is_unicyclic(r) << '\n';
}
```

リポジトリのルートで `g++ -std=c++17 -I. main.cpp` のようにコンパイルします。出力は次のとおりです。

```text
edges=6 components=4 trees=1 cycle_rank=3 forest=false
0: size=3 edges=3 cycle_rank=1 tree=false unicyclic=true
3: size=1 edges=1 cycle_rank=1 tree=false unicyclic=true
4: size=2 edges=2 cycle_rank=1 tree=false unicyclic=true
6: size=1 edges=0 cycle_rank=0 tree=true unicyclic=false
```

成分は、0-1-2（三角形）、3（自己ループ）、4-5（多重辺）、6（孤立頂点）の 4 つです。木は孤立頂点 6 だけなので `trees=1` です。全体の閉路階数 $3$ は、成分ごとの $1+1+1+0$ の和で、`false` を返した 3 回の `add_edge` の回数とも一致します。ABC292 D のように「すべての成分で辺数と頂点数が等しいか」を調べるなら、`roots()` の各根に `is_unicyclic` を呼びます。この例では根 6 で `unicyclic=false` なので、成り立ちません。

## 早見表

| 操作 | 戻り値 | 内容 |
| --- | --- | --- |
| `GraphUnionFind(n)` | なし | 頂点 $0,\dots,n-1$、辺なし。引数なしは頂点 $0$ 個。`n < 0` は `std::length_error` |
| `reset(n)`、`reset()` | `void` | 辺をすべて消す。`reset()` は頂点数を変えない。`n < 0` は `std::length_error` で、状態は変わらない |
| `add_edge(u, v)` | `bool` | 無向辺を 1 本追加する。別の成分をつないだときだけ `true`。`false`（同じ成分）でも辺は追加される |
| `edge_count()` | `long long` | これまでに追加した辺の総数 |
| `edge_count(v)` | `long long` | `v` を含む成分の辺数 |
| `cycle_rank()` | `long long` | 全体の閉路階数。辺数 $-$ 頂点数 $+$ 成分数 |
| `cycle_rank(v)` | `long long` | `v` を含む成分の閉路階数。辺数 $-$ 頂点数 $+1$ |
| `tree_component_count()` | `int` | 木の成分（閉路階数 $0$）の個数。孤立頂点も数える |
| `is_forest()` | `bool` | すべての成分が木か。頂点 $0$ 個でも `true` |
| `is_tree(v)` | `bool` | `v` を含む成分が木か（`cycle_rank(v) == 0`） |
| `is_unicyclic(v)` | `bool` | `v` を含む成分の閉路階数が $1$ か（辺数と頂点数が等しい） |
| `vertex_count()`、`component_count()`、`connected()` | `int`、`int`、`bool` | 頂点数、成分数（孤立頂点も数える）、成分数が 1 以下か。頂点 $0$ 個でも `connected()` は `true` |
| `root(v)`、`leader(v)`、`is_root(v)`、`same(u, v)`、`size(v)`、`roots()`、`groups()`、`component_ids()` | | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) と同じ |

## 計算量と注意点

$N$ を頂点数、$\alpha$ を逆アッカーマン関数とします。内部は [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) の親配列に、根ごとの閉路階数（`long long`）を足したもので、空間は $O(N+1)$ です。

| 操作 | 時間 |
| --- | --- |
| 構築、`reset` | $O(N+1)$（$N$ は構築後の頂点数） |
| `add_edge`、`root`、`same`、`size`、`edge_count(v)`、`cycle_rank(v)`、`is_tree(v)`、`is_unicyclic(v)` | 償却 $O(\alpha(N))$ |
| `edge_count()`、`cycle_rank()`、`tree_component_count()`、`is_forest()`、`component_count()`、`connected()` | $O(1)$ |
| `roots()`、`groups()`、`component_ids()` | $O(N+1)$ |

- 頂点は $0\le v<N$ です。範囲外は `assert` で検査するだけで、`NDEBUG` を定義すると未定義動作です。`n < 0` の構築と `reset(n)` は `std::length_error` で、`reset(n)` は状態を変えません。辺数が `long long` の上限に達していると、`add_edge` は `std::overflow_error` を投げて何も変えません（実用上は起こりません）。
- `add_edge` の `false` は、その辺が閉路を作ったことを表し、辺は追加済みです。辺の削除はできません。やり直すときは `reset` を使います。`true` が「別の成分をつないだ」を表すので、[BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html) の `add_edge`（追加後に両端を含む成分が二部グラフか）とは戻り値の意味が違います。
- 全体が 1 本の木かは `component_count() == 1 && is_forest()` で調べます。頂点が $0$ 個のとき `connected()` と `is_forest()` はどちらも `true` なので、`connected() && is_forest()` は空のグラフでも `true` になります。`is_forest()` だけでは連結とは限らず、`is_tree(v)` は `v` の成分だけの判定です。
- `merge`、`unite`、`merge_info`、`add_vertex` は使えません（`UnionFind` を private 継承し、照会だけを公開しています）。成分の併合は `add_edge` で行い、頂点数は構築と `reset(n)` で決めます。
- 代表元の決まり方（サイズの大きい成分の根が残り、同サイズなら `add_edge(u, v)` の `u` 側の根が残る）は `UnionFind` と同じで、併合のたびに変わるとは限りません。変わるのは、`true` を返した `add_edge` で吸収される側の成分の頂点だけです。`const` 参照から呼べるのは、`vertex_count`、`component_count`、`connected`、`is_root`、`roots`、`edge_count()`、`cycle_rank()`、`tree_component_count()`、`is_forest()` です。ほかは経路圧縮で内部を書き換えます。
- 頂点が $0$ 個のとき、`connected()` と `is_forest()` は `true`、`component_count()`、`tree_component_count()`、`cycle_rank()`、`edge_count()` は $0$ です。

## Verify

- [AtCoder ABC292 D](https://atcoder.jp/contests/abc292/tasks/abc292_d)（`tests/verify/unionfind_history/abc292_d.test.cpp`）: 入力の頂点番号は 1 始まりなので 1 を引いて `add_edge` を呼び、`roots()` のすべての根で `is_unicyclic` が成り立つかを `Yes` / `No` で出力します。AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。
- 回帰テスト `tests/unionfind_components.cpp`: 自己ループと多重辺を含むランダムなグラフで、辺を 1 本足すごとに、`add_edge` の戻り値、成分数、辺数、閉路階数、木の個数、`is_forest`、各頂点の `edge_count(v)`、`cycle_rank(v)`、`is_tree`、`is_unicyclic` を、隣接リストから探索し直した結果と照合します。空のグラフ、`reset`、`reset(-1)` の `std::length_error` も調べます。
