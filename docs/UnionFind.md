---
title: UnionFind
documentation_of: //DataStructure/UnionFind.hpp
---

## 概要

辺を追加しながら、二頂点が同じ連結成分にあるか、成分のサイズや個数を調べます。頂点は $0$ 始まりで、成分ごとに代表元（根）が 1 つあります。目的に合う操作を選びます。履歴、成分ごとの値、ポテンシャル、辺の削除が要るときは、下の「他の型との使い分け」を見てください。

| 目的 | 使うもの |
| --- | --- |
| つながっているか、成分のサイズ・個数を知る | `same(u, v)`、`size(v)`、`component_count()` |
| 辺が新しく成分をつなぐかを知る（クラスカル法の採用判定、閉路検出） | `unite(u, v)`。併合したら `true` |
| 併合後の代表元を使う | `merge(u, v)`。代表元を `int` で返す |
| 併合のたびに、自前の配列で成分ごとの値を更新する | `merge_info(u, v)`。`{残る根, 吸収された根}` |
| 成分ごとの頂点一覧、頂点ごとの成分番号 | `groups()`、`component_ids()`（代表元の一覧は `roots()`） |
| 頂点の追加、辺をすべて消して作り直す | `add_vertex()`、`reset()`、`reset(n)` |

## 他の型との使い分け

`UnionFind` は最新の状態だけを持ちます。辺は消せず、過去の状態も調べられません。履歴、成分ごとの値、グラフとしての性質が要るときは、次の型を使います。

| 目的 | 使うもの |
| --- | --- |
| 併合を新しい順に取り消す（DFS しながら辺を足しては戻す）。取り消した状態へは戻れない | [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html)。`snapshot()`、`rollback(t)`、`undo()` |
| 更新は最新の状態だけでよく、過去の時刻 `t` の状態や、二頂点が初めてつながった時刻を調べる | [PartiallyPersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentUnionFind.hpp.html)。`same(u, v, t)`、`first_connected(u, v)` |
| 過去の任意の版から枝分かれして更新し、どの版も調べる | [PersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentUnionFind.hpp.html)。`merge(u, v, t)`、`fork(t)` |
| 成分ごとの値を可換モノイド（`S`、`op`、`e`）で集約し、成分全体に値を足す・上書きする。頂点ごとの値は持たない | [UnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFindWithData.hpp.html)。`component_data(v)`、`apply(v, x)`、`set_component_data(v, x)` |
| 頂点ごとの値を持ち、点更新に合わせて成分の和・最小値などを自動で保つ | [UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) |
| 辺の本数、閉路階数（成分では辺数 - 頂点数 + 1）、木・森かどうか。自己ループと多重辺も 1 本ずつ数える | [GraphUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/GraphUnionFind.hpp.html)。`add_edge(u, v)` |
| 辺を足しながら二部グラフかを判定し、2 彩色を求める | [BipartiteUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/BipartiteUnionFind.hpp.html) |
| 頂点間の差（ポテンシャル）を持つ | [Potentialized_UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/Potentialized_UnionFind.hpp.html) |
| ポテンシャルを持ち、併合を取り消す | [RollbackPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackPotentializedUnionFind.hpp.html) |
| ポテンシャルを持ち、過去の時刻の状態を調べる | [PartiallyPersistentPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentPotentializedUnionFind.hpp.html) |
| ポテンシャルと、成分ごとの値を持つ | [PotentializedUnionFindWithData](https://mkr33m.github.io/mkreem_library/DataStructure/PotentializedUnionFindWithData.hpp.html) |
| 辺の削除もある（問い合わせの答えは最後にまとめて求めてよい） | [OfflineDynamicConnectivity](https://mkr33m.github.io/mkreem_library/Graph/OfflineDynamicConnectivity.hpp.html)。操作を先に登録し、`solve()` でまとめて答える |

履歴を持つ 3 型は、何ができれば足りるかで選びます。併合を取り消すだけなら RollbackUnionFind、過去の状態を照会するだけなら PartiallyPersistentUnionFind、過去の版から更新を続けるなら PersistentUnionFind です。いずれも経路圧縮をしないので、照会は $O(\log(N+1))$（PersistentUnionFind は $O(\log^2(N+1))$）かかり、`groups()` や `add_vertex()` もありません。履歴が要らなければ、償却 $O(\alpha(N))$ の `UnionFind` を使います。

UnionFindWithData と GraphUnionFind は `UnionFind` を非公開継承しています。`root`・`same`・`size`・`groups` などの照会は同じ意味で使えますが、`UnionFind&` としては渡せません。併合は、UnionFindWithData では `merge`・`unite`・`merge_info`、GraphUnionFind では `add_edge` で行います。

## 使用例

上から順に実行したときの戻り値や結果を、コメントに示します。

```cpp
#include "DataStructure/UnionFind.hpp"

UnionFind uf(6);                  // 頂点 0..5、成分数 6
uf.merge(3, 0);                   // 3。同サイズなので u 側の根 3 が残る
uf.unite(0, 1);                   // true。成分は {0, 1, 3}
uf.unite(1, 3);                   // false。すでに同じ成分
uf.merge_info(4, 5);              // {4, 5}（残る根 4、吸収された根 5）
uf.merge_info(5, 3);              // {3, 4}。大きい成分の根 3 が残る
uf.merge_info(0, 4);              // {3, -1}。すでに同じ成分

uf.same(1, 5);                    // true
uf.size(5);                       // 5
uf.component_count();             // 2
uf.roots();                       // {2, 3}
uf.component_ids();               // {1, 1, 0, 1, 1, 1}
uf.groups();                      // { {2}, {0, 1, 3, 4, 5} }。代表元 2, 3 の順

uf.add_vertex();                  // 6。成分数は 3
uf.reset();                       // 頂点数は 7 のまま、すべて孤立頂点
```

`merge_info` で成分ごとの和を自前の配列に持つ例です。根の添字に和を置き、残る根へ吸収された根の和を足します。

```cpp
#include <vector>
#include "DataStructure/UnionFind.hpp"

UnionFind uf(4);
std::vector<long long> total{5, 8, 1, 7};
auto join = [&](int u, int v) {
    auto [keep, absorbed] = uf.merge_info(u, v);
    if (absorbed != -1) total[keep] += total[absorbed];
};
join(0, 1);                       // total[0] = 13
join(2, 1);                       // total[0] = 14（吸収されたのは根 2）
long long s = total[uf.root(1)];  // 14
```

## 操作一覧

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `UnionFind()` | 頂点 $0$ 個 | $O(1)$ |
| `UnionFind(n)` | 孤立頂点 $n$ 個。$n<0$ は `std::length_error` | $O(n+1)$ |
| `vertex_count()` | 頂点数 | $O(1)$ |
| `component_count()` | 成分数（孤立頂点を含む） | $O(1)$ |
| `connected()` | 成分数が $1$ 以下なら `true` | $O(1)$ |
| `root(v)`、`leader(v)` | $v$ の代表元 | 償却 $O(\alpha(N))$ |
| `is_root(v)` | $v$ が代表元か | $O(1)$ |
| `same(u, v)` | 同じ成分か | 償却 $O(\alpha(N))$ |
| `size(v)` | $v$ を含む成分の頂点数 | 償却 $O(\alpha(N))$ |
| `merge(u, v)` | 併合し、併合後の代表元（`int`）を返す。すでに同じ成分ならその代表元 | 償却 $O(\alpha(N))$ |
| `unite(u, v)` | 併合したら `true`、すでに同じ成分なら `false` | 償却 $O(\alpha(N))$ |
| `merge_info(u, v)` | `{残る根, 吸収された根}`（`std::pair<int, int>`）を返す。すでに同じ成分なら `{代表元, -1}` | 償却 $O(\alpha(N))$ |
| `roots()` | 代表元を昇順に並べた `std::vector<int>` | $O(N+1)$ |
| `groups()` | 成分ごとの頂点番号の列（`std::vector<std::vector<int>>`）。成分は代表元の昇順、各成分内は頂点番号の昇順 | $O(N+1)$ |
| `component_ids()` | 頂点ごとの成分番号（`std::vector<int>`）。番号は `groups()` の添字と同じ | $O(N+1)$ |
| `add_vertex()` | 孤立頂点を末尾に追加し、その番号を返す | 償却 $O(1)$ |
| `reset(n)` | 頂点数を $n$ にして、すべて孤立頂点に戻す | $O(n+1)$ |
| `reset()` | 頂点数はそのまま、すべて孤立頂点に戻す | $O(N+1)$ |

## 計算量

$N$ を頂点数、$\alpha$ を逆アッカーマン関数とします。内部は親配列 1 本で、根には成分サイズの負数、それ以外には親の頂点番号を入れます。空間は頂点あたり `int` 1 個の $O(N+1)$ です。

- `root` を通る操作が償却 $O(\alpha(N))$ なのは、サイズによる併合と、通った経路の全頂点を根へつなぎ直す経路圧縮を併用するためです。圧縮は反復で行うので、追加空間は $O(1)$ です。
- `groups` と `component_ids` は、途中で併合せずに全頂点の根を求めます。根につないだ頂点の親は再び書き換わらないので、1 回の呼び出しが $O(N+1)$ 時間で、$\alpha(N)$ は付きません。追加空間は出力を含めて $O(N+1)$ です。

## 注意点

- 頂点番号は $0\le v<N$ です。範囲外は `assert` で検査するだけで、`NDEBUG` を定義すると未定義動作です。頂点数が負の構築や `reset(n)`、頂点数が `INT_MAX` のときの `add_vertex()` は `std::length_error` を投げます。`reset(n)` が投げたときは状態を変えません。
- 併合では、サイズの大きい成分の根が残ります。同サイズなら `u` 側の根が残ります。代表元は併合で変わるので、`root(v)` の結果は併合をはさんで使い回さないでください。
- `merge` が返すのは代表元で、併合の成否ではありません。代表元が $0$ のとき `if (uf.merge(u, v))` は併合しても偽になるので、成否には `unite` を使います。[UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) の `merge` は成否の `bool` を、[PersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentUnionFind.hpp.html) の `merge` は新しい版の番号を返し、`UnionFind` の `merge` とは戻り値が違います。RollbackUnionFind、PartiallyPersistentUnionFind、UnionFindWithData の `merge`・`unite`・`merge_info` は `UnionFind` と同じ意味です。
- 代表元は成分の最小の頂点とは限りません。`roots()`、`groups()`、`component_ids()` は、どれも代表元の昇順で成分を扱います。`roots()[k]` が `groups()[k]` の代表元で、`component_ids()[v] == k` なら $v$ は `groups()[k]` に含まれます。最小の頂点の順にしたいときは、`groups()` の各成分の先頭で並べ替えます。
- 頂点が $0$ 個のとき、`roots()`、`groups()`、`component_ids()` は空で、`component_count()` は $0$、`connected()` は `true` です。
- `root`、`leader`、`same`、`size`、`merge`、`unite`、`merge_info`、`groups`、`component_ids` は経路圧縮で内部を書き換えるので、`const` 参照からは呼べません。
- 辺の削除や併合の取り消しはできません。最初からやり直すには `reset` を使います。取り消しや過去の状態の照会が要るときは、「他の型との使い分け」の履歴を持つ型を使います。辺の削除があり、答えを後でまとめて求めてよい問題は、[OfflineDynamicConnectivity](https://mkr33m.github.io/mkreem_library/Graph/OfflineDynamicConnectivity.hpp.html) の対象です。

## Verify

- [Library Checker: Unionfind](https://judge.yosupo.jp/problem/unionfind)（`tests/verify/unionfind/unionfind.test.cpp`）: `merge` と `same` を使います。
- [Library Checker: Range Parallel Unionfind](https://judge.yosupo.jp/problem/range_parallel_unionfind)（`tests/verify/unionfind/range_parallel_unionfind.test.cpp`）: 区間の長さ $2^d$ ごとに `UnionFind` を持ち、`unite` が `true` のときだけ下の段へ伝えます。併合時の両成分の値の積を足す部分には、[UF_ComponentSum](https://mkr33m.github.io/mkreem_library/DataStructure/UF_ComponentSum.hpp.html) の `merge_with` を使います。
- 回帰テスト `tests/unionfind.cpp`: 素朴な分割管理と、併合の戻り値、`roots`、`groups`、`component_ids`、`add_vertex`、`reset` の結果や順序を照合します。
