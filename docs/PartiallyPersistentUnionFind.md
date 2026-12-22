---
title: PartiallyPersistentUnionFind
documentation_of: //DataStructure/PartiallyPersistentUnionFind.hpp
---

## 概要

辺（併合）を 1 本ずつ足しながら、**過去の時点**について、連結かどうか、成分のサイズ、成分数を調べる Union-Find です（部分永続）。更新できるのは最新の状態だけで、過去の状態は読み取り専用です。更新と照会は交互に行えます。二頂点が**初めてつながった時刻**は `first_connected(u, v)` が直接返すので、時刻の二分探索は要りません。

時刻は更新の通し番号です。時刻 $0$ は全頂点が孤立した初期状態、時刻 $t$ は「$t$ 回目の更新の直後」です。`merge`、`unite`、`merge_info` は、すでに同じ成分で何も変わらないときも時刻を 1 進めます。照会は、引数の末尾に時刻 `t` を渡すとその時点の状態を、渡さないと最新の状態を調べます。頂点は 0-indexed です。辺を 1 本足すごとに更新をちょうど 1 回呼べば、時刻がそのまま辺の番号になります。

| 目的 | 使うもの |
| --- | --- |
| 過去の時点の連結性・サイズ・成分数。二頂点が初めてつながる時刻 | `PartiallyPersistentUnionFind`（このページ） |
| 最新の状態だけでよい。`groups()`、`roots()`、`add_vertex()` も使いたい | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html)。償却 $O(\alpha(N))$ |
| 過去の版から枝分かれして更新する | [PersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentUnionFind.hpp.html) |
| 更新を取り消して、別の更新を試す | [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html) |
| 頂点間の差（ポテンシャル）も過去の時点で調べる | [PartiallyPersistentPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentPotentializedUnionFind.hpp.html) |
| 成分ごとの和や最小値を保つ（履歴は持たない） | [UnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFindWithData.hpp.html) |

辺を重みの昇順に、1 本につき更新を 1 回ずつ呼んで足したとします。異なる 2 頂点 $u$、$v$ について `first_connected(u, v)` が正の $k$ を返したとき、$u$ から $v$ への経路が通る辺の最大の重みの最小値は、$k$ 番目に足した辺の重みです。足した順に重みを `std::vector` の `w` へ入れてあれば、0-indexed なので `w[k - 1]` です。`u == v` で返る `0` や、未連結の `std::nullopt` には対応する辺がないので、`w[k - 1]` は使えません。

## 使用例

C++17 以降でコンパイルします。重複した併合（時刻 2）も時刻を進めること、時刻を指定した照会、`first_connected` の結果を示します。

```cpp
#include "DataStructure/PartiallyPersistentUnionFind.hpp"
#include <cstddef>
#include <iostream>

int main() {
    std::cout << std::boolalpha;
    PartiallyPersistentUnionFind uf(6);  // 頂点 0..5。時刻 0 では全頂点が孤立

    uf.merge(0, 1);                      // 時刻 1。同サイズなので u 側の根 0 が残る
    uf.unite(1, 0);                      // 時刻 2。同じ成分なので false。状態は変わらない
    uf.merge(3, 0);                      // 時刻 3。大きい成分の根 0 が残る
    uf.merge(4, 2);                      // 時刻 4。同サイズなので u 側の根 4 が残る
    auto [keep, absorbed] = uf.merge_info(1, 2);  // 時刻 5。根 0 が根 4 を吸収して {0, 4}
    std::cout << keep << ' ' << absorbed << ' ' << uf.time() << '\n';

    // 末尾に時刻 t を渡すと、t 回目の更新の直後の状態を調べる
    for (std::size_t t = 0; t <= uf.time(); ++t)
        std::cout << "t=" << t << " root(3)=" << uf.root(3, t) << " same(1,3)=" << uf.same(1, 3, t)
                  << " size(0)=" << uf.size(0, t) << " components=" << uf.component_count(t) << '\n';

    // 二頂点が初めてつながった時刻。最新でも未連結なら std::nullopt
    for (int v = 2; v <= 5; ++v) {
        auto t = uf.first_connected(3, v);
        std::cout << "first_connected(3," << v << ")=";
        if (t) std::cout << *t << '\n';
        else std::cout << "none\n";
    }
}
```

リポジトリのルートで `g++ -std=c++17 -I. main.cpp` のようにコンパイルします。出力は次のとおりです。

```text
0 4 5
t=0 root(3)=3 same(1,3)=false size(0)=1 components=6
t=1 root(3)=3 same(1,3)=false size(0)=2 components=5
t=2 root(3)=3 same(1,3)=false size(0)=2 components=5
t=3 root(3)=0 same(1,3)=true size(0)=3 components=4
t=4 root(3)=0 same(1,3)=true size(0)=3 components=3
t=5 root(3)=0 same(1,3)=true size(0)=5 components=2
first_connected(3,2)=5
first_connected(3,3)=0
first_connected(3,4)=5
first_connected(3,5)=none
```

1 行目は、時刻 5 の `merge_info(1, 2)` の結果 `{0, 4}` と `time()` です。時刻 2 の `unite(1, 0)` は何も変えませんが時刻は進むので、時刻 1 と 2 は同じ状態です。3 は時刻 3 で 0 の成分に入るので、`root(3, t)` は時刻 3 で 3 から 0 に変わり、`same(1, 3, t)` はそこから `true` です。`first_connected(3, 2)` は、3 を含む成分と 2 を含む成分が時刻 5 で併合されるので 5 です。同じ頂点は `0`、頂点 5 は最後まで孤立なので `std::nullopt` です。

## 早見表

角括弧の `t` は省略でき、省略すると最新の状態（`t = time()`）を調べます。

| 操作 | 戻り値 | 内容 |
| --- | --- | --- |
| `PartiallyPersistentUnionFind(n)` | なし | 頂点 $0,\dots,n-1$ が孤立した時刻 $0$ の状態。引数なしは頂点 $0$ 個。`n < 0` は `std::length_error` |
| `reset(n)`、`reset()` | `void` | 履歴を捨てて時刻 $0$ に戻す。`reset()` は頂点数を変えない。`n < 0` は `std::length_error` で、状態は変わらない |
| `time()` | `std::size_t` | 最新の時刻（これまでの更新回数） |
| `vertex_count()` | `int` | 頂点数 |
| `merge(u, v)` | `int` | 併合し、併合後の根を返す。すでに同じ成分ならその根。時刻が 1 進む |
| `unite(u, v)` | `bool` | 併合したら `true`、すでに同じ成分なら `false`。時刻が 1 進む |
| `merge_info(u, v)` | `std::pair<int, int>` | `{残る根, 吸収された根}`。すでに同じ成分なら `{根, -1}`。時刻が 1 進む |
| `root(v[, t])`、`leader(v[, t])` | `int` | 時刻 `t` の根 |
| `same(u, v[, t])` | `bool` | 同じ成分か |
| `size(v[, t])` | `int` | `v` を含む成分の頂点数 |
| `component_count([t])` | `int` | 成分数（孤立頂点も数える） |
| `connected([t])` | `bool` | 成分数が 1 以下か。頂点 $0$ 個でも `true` |
| `first_connected(u, v)` | `std::optional<std::size_t>` | `same(u, v, t)` が真になる最小の `t`。`u == v` なら $0$、最新でも未連結なら `std::nullopt` |

## 計算量と注意点

$N$ を頂点数とします。経路圧縮はしません（過去の親を書き換えると履歴が壊れるためです）。サイズによる併合で木の深さが $O(\log N)$ に収まるので、根をたどる操作はどれも $O(\log(N+1))$ です。

| 操作 | 時間 |
| --- | --- |
| `merge`、`unite`、`merge_info` | 償却 $O(\log(N+1))$（履歴を持つ動的配列への追加を含む） |
| `root`、`leader`、`same`、`size`、`first_connected` | $O(\log(N+1))$ |
| `component_count(t)` | $O(\log(N+1))$ |
| `connected()`、`connected(t)`、`component_count()`、`time()`、`vertex_count()` | $O(1)$ |
| 構築 | $O(N+1)$ |
| `reset(n)` | $O(M+N+1)$（$M$ は `reset` 前の頂点数） |

`first_connected` は、時刻を二分探索せず、二頂点から根へ向かう辺を時刻の小さい順にたどって求めます。空間は $O(N+1)$ です。履歴に残るのは併合に成功した更新だけなので、重複した更新が何回あっても増えません。

- 頂点は $0\le v<N$、時刻は $0$ 以上 `time()` 以下です。範囲外は `assert` で検査するだけで、`NDEBUG` を定義すると未定義動作です。`n < 0` の構築と `reset(n)` は `std::length_error` を投げます（`reset(n)` は状態を変えません）。更新回数が `std::size_t` の上限に達した後の更新も `std::length_error` ですが、実用上は起こりません。
- `merge` が返すのは根（`int`）で、併合の成否ではありません。根が $0$ のとき `if (uf.merge(u, v))` は併合しても偽になります。成否は `unite`、または `merge_info` の第 2 要素（`-1` なら併合なし）で調べます。併合ではサイズの大きい成分の根が残り、同サイズなら `u` 側の根が残ります。
- 更新できるのは最新の状態だけです。過去の時刻から枝分かれするなら [PersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentUnionFind.hpp.html)、取り消して別の更新を試すなら [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html) を使います。
- 時刻 `t` の根は、最新の根とは限りません。時刻 `t` の成分のサイズは、`size(v, t)` に頂点 `v` を渡して求めます。最新の根 `root(v)` を渡すと、別の成分のサイズになることがあります。
- 照会はすべて `const` で、経路圧縮で内部を書き換えません。[UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) の `groups()`、`roots()`、`component_ids()`、`is_root()`、`add_vertex()` はありません。時刻 `t` の成分の一覧が要るときは、各頂点に `root(v, t)` を呼んでまとめます。
- `first_connected` が一度返した値は、以後の更新で変わりません。`std::nullopt` の二頂点も、後の更新でつながれば値が返ります。値の有無を調べてから `*` で取り出します。
- 頂点が $0$ 個のとき、`connected()` は `true`、`component_count()` は $0$ です。

## Verify

- [Library Checker: Unionfind](https://judge.yosupo.jp/problem/unionfind)（`tests/verify/unionfind_history/partial.test.cpp`）: 更新の途中で `time()` を控え、全更新のあとに `same(u, v, t)` で答えます。`first_connected(u, v)` が `t` 以下かどうかとも照合します。
- [AtCoder AGC002 D](https://atcoder.jp/contests/agc002/tasks/agc002_d)（`tests/verify/unionfind_history/agc002_d.test.cpp`）: 辺をすべて足してから、クエリごとに辺の本数 `t` を二分探索します。`root(v, t)` と `size(v, t)` で、二つの成分の頂点数の和（同じ成分なら 1 つ分）が $z$ 以上かを調べます。AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。
- 回帰テスト `tests/unionfind_history.cpp`: `PartiallyPersistentUnionFind` について、各時刻の全頂点の代表元を保存する素朴な実装と、重複を含むランダムな併合列の全時刻を照合します。`merge`、`unite`、`merge_info` の戻り値、`root`、`size`、`same`、`component_count`、`connected` の時刻指定と最新、`first_connected`（二頂点を入れ替えたものも）を比べます。10 万回の重複した併合のあとの時刻、頂点数 4096 の深い履歴、`reset` も調べます。
