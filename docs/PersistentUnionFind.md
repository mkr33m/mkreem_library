---
title: PersistentUnionFind
documentation_of: //DataStructure/PersistentUnionFind.hpp
---

## 概要

辺を足すたびに新しい「版」を作り、過去の任意の版から枝分かれして更新できる UnionFind です（完全永続）。更新は元の版を書き換えず、新しい版の番号を返します。どの版でも、同じ成分か、成分のサイズ、成分数を調べられます。

- 版は $0$ 始まりの `int` で、版 $0$ は全頂点が孤立した初期状態です。`merge` と `fork` を呼ぶたびに、版が 1 つ増えます。
- 辺を足すのは `merge(u, v, t)`（版 `t` に辺 `u`-`v` を足す）、版の複製は `fork(t)` です。どちらも新しい版の番号を返します。
- 照会は `same(u, v, t)`、`size(v, t)`、`root(v, t)`、`component_count(t)`、`connected(t)` です。
- `fork` 以外は、末尾の `t` を省くと最新の版（最後に作った版）が対象です。
- 頂点は 0-indexed です。C++17 以上が必要です。

| 目的 | 使うもの |
| --- | --- |
| 最新の状態だけでよい | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html)。償却 $O(\alpha(N))$ |
| 併合を新しい順に取り消す。版の木を先読みできれば、DFS で辺を足しては戻せる | [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html)。照会は $O(\log(N+1))$ |
| 更新は最新の状態だけでよい。過去の時刻の状態や、二頂点が初めてつながった時刻を調べる | [PartiallyPersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentUnionFind.hpp.html)。枝分かれしないならこちらが軽く、照会は $O(\log(N+1))$ |
| 過去の任意の版から枝分かれして更新する。版の木を先読みして DFS できない（強制オンラインなど） | このページの `PersistentUnionFind`。照会は $O(\log^2(N+1))$ |

## 使用例

版を作り、古い版から枝分かれしても、元の版が変わらないことを確かめる例です。コメントが各行の戻り値や結果です。

```cpp
#include "DataStructure/PersistentUnionFind.hpp"

int main() {
    PersistentUnionFind uf(5);    // 頂点 0..4。版 0 は全頂点が孤立
    int v1 = uf.merge(0, 1);      // 1。最新の版 0 に辺 0-1 を足す
    int v2 = uf.merge(1, 2);      // 2。最新の版 1 に辺 1-2 を足す
    int v3 = uf.merge(1, 3, v1);  // 3。版 1 から枝分かれして辺 1-3 を足す
    int v4 = uf.merge(0, 2, v2);  // 4。版 2 で連結済みの辺でも、新しい版番号を返す
    int v5 = uf.fork(v1);         // 5。版 1 と同じ状態の版

    uf.same(1, 2, v2);            // true
    uf.same(1, 2, v3);            // false。版 3 に辺 1-2 はない
    uf.same(1, 3, v1);            // false。枝分かれしても版 1 は変わらない
    uf.same(1, 3, v2);            // false。版 2 も変わらない
    uf.size(0, v2);               // 3
    uf.size(0, v4);               // 3。版 2 と同じ状態
    uf.component_count(v3);       // 3。{0, 1, 3}、{2}、{4}
    uf.component_count(v5);       // 4。{0, 1}、{2}、{3}、{4}
    uf.root(2, v2);               // 0
    uf.same(1, 2);                // false。t を省くと最新の版 5（版 1 と同じ状態）が対象
}
```

各版の状態です（孤立した頂点は省いています）。

| 版 | 作り方 | 成分 |
| --- | --- | --- |
| 0 | 初期状態 | すべて孤立 |
| 1 | 版 0 に辺 0-1 | {0, 1} |
| 2 | 版 1 に辺 1-2 | {0, 1, 2} |
| 3 | 版 1 に辺 1-3 | {0, 1, 3} |
| 4 | 版 2 に辺 0-2 | {0, 1, 2}。連結済みなので版 2 と同じ状態 |
| 5 | 版 1 を `fork` | {0, 1} |

## 早見表

$N$ を頂点数、$V$ を版を作った回数（`merge` と `fork` の呼び出し回数）、$K$ を異なる成分を結んだ `merge` の回数とします。`t` は $0\le t<$ `version_count()` の版番号です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `PersistentUnionFind(n)` | 版 $0$ だけを持つ状態を作る。頂点は $n$ 個で、`n` の既定は $0$。$n<0$ は `std::length_error` | $O(\log(n+1))$ |
| `reset(n)`、`reset()` | 履歴をすべて捨てて、版 $0$ だけの状態に戻す。`reset()` は頂点数を変えない | $O(\log(n+1))$ と、捨てる履歴の解放 |
| `vertex_count()` | 頂点数 | $O(1)$ |
| `version()` | 最新の版番号（最後に作った版） | $O(1)$ |
| `version_count()` | 版の個数（`version() + 1`） | $O(1)$ |
| `merge(u, v, t)`、`merge(u, v)` | 版 `t` に辺 `u`-`v` を足した新しい版を作り、その番号を返す。連結済みでも新しい版を作る。`t` を省くと最新の版 | 償却 $O(\log^2(N+1))$ |
| `fork(t)` | 版 `t` と同じ状態の新しい版を作り、その番号を返す。`t` は省略できない | 償却 $O(1)$ |
| `same(u, v, t)`、`same(u, v)` | 版 `t` で同じ成分か | 最悪 $O(\log^2(N+1))$ |
| `root(v, t)`、`leader(v, t)`（`t` は省略可） | 版 `t` での代表元 | 最悪 $O(\log^2(N+1))$ |
| `size(v, t)`、`size(v)` | 版 `t` で `v` を含む成分の頂点数 | 最悪 $O(\log^2(N+1))$ |
| `component_count(t)`、`component_count()` | 版 `t` の成分数（孤立した頂点も数える） | $O(1)$ |
| `connected(t)`、`connected()` | 版 `t` の成分数が $1$ 以下か。頂点が $0$ 個でも `true` | $O(1)$ |

`unite`、`merge_info`、`groups`、`roots`、`component_ids`、`add_vertex`、`is_root` はありません。照会はすべて `const` です。

## 計算量と注意点

### 計算量

過去の版を書き換えられないので、経路圧縮はしません。サイズによる併合で、根までの辺を $O(\log N)$ 本に抑えます。各頂点の親（根ならサイズ）は、頂点番号を 3 ビットずつ見る疎な 8 分木に持たせています。木の深さは $O(\log_8 N)$ で、辺を 1 本たどるごとにその分かかるので、根・サイズの照会は最悪 $O(\log^2(N+1))$ です。併合は 2 頂点の根を求めたあと、更新する 2 本の経路の節点だけを複製します。複製は $O(\log(N+1))$ なので、併合も $O(\log^2(N+1))$ で、版の配列と節点のページを伸ばす分があるため償却です。

空間は $O(1+V+K\log(N+1))$ です。

- 節点は 8192 個ずつのページで確保します。最初のページは、最初に成功した併合で作ります。連結済みの辺の `merge` と `fork` は、版を 1 つ増やすだけで節点を作りません。
- 頂点数に比例する領域は持たないので、$N$ が大きくても作れます。
- 成功した併合 1 回で作る節点は、$L=\max(1,\lceil\log_8 N\rceil)$ として $L$ 個から $2L-1$ 個です。1 節点は `int` 8 個で、4 バイトなら 32 バイトです。$N=2\times10^5$（$L=6$）、$K=2\times10^5$ なら、節点の合計は最大でも約 70 MB です。

構築と `reset` は頂点数に比例せず、$O(\log(N+1))$ です。`reset` では、それまでの履歴を解放する時間も加わります。

### 注意点

- `merge` の戻り値は、代表元でも成否でもなく、新しい版の番号です。常に $1$ 以上なので、`if (uf.merge(u, v, t))` は意味がありません。併合が成功するかは、足す前に `same(u, v, t)` で調べるか、新しい版と元の版の `component_count` を比べます。
- 連結済みの辺でも、`merge` は新しい版を作ります。版の番号は `merge` と `fork` を呼んだ順に付くので、枝分かれのあとでは、版 $t$ が「$t$ 回併合した状態」とは限りません。
- `t` を省いたときの最新の版は、最後に作った版です。辺がいちばん多い版とは限りません。古い版から枝分かれして更新するときは、`t` を省かずに渡します。
- 併合後に残る根は、サイズが大きい成分の根で、同サイズなら `u` 側の根です。代表元は版ごとに決まり、版が違えば同じ頂点でも変わることがあります。
- 頂点は $0\le v<N$、版は $0\le t<$ `version_count()` です。範囲外は `assert` で検査するだけで、`NDEBUG` を定義すると未定義動作です。
- 版の個数が `INT_MAX` に達したあとの `merge`・`fork`、節点の総数が `INT_MAX` に達したあとに節点が要る `merge` は、`std::length_error` を投げます。通常は、先にメモリが尽きます。頂点数が負の構築や `reset(n)` も `std::length_error` です。
- `reset` は版 $0$ 以外のすべての版を捨てます。控えておいた版番号は無効で、新しい版が同じ番号で作られることもあります。

## Verify

- [Library Checker: Persistent Unionfind](https://judge.yosupo.jp/problem/persistent_unionfind)（`tests/verify/unionfind_history/persistent.test.cpp`）: 辺を足すクエリでは、入力の `k` が指す版（`-1` は初期版）に `merge(u, v, 版)` で辺を足し、戻り値を、そのクエリが作った版として控えます。連結を問うクエリは、`k` が指す版で `same(u, v, 版)` を調べます。版を作るのは辺を足すクエリだけです。同じ問題を、版の木を先に読んで DFS する [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html) で解く検証（`tests/verify/unionfind_history/rollback.test.cpp`）もあります。
- 回帰テスト `tests/unionfind_history.cpp`: 頂点ごとに成分の代表元を持つ素朴な実装と、乱数の操作列で照合します。最新の版と過去の版の両方から `merge` と `fork` で版を作り、全版の根・サイズ・連結判定・成分数が一致するかを調べます。頂点数が 8 のべき乗の前後（木の段数が変わる境界）での枝分かれ、`INT_MAX` 頂点、`reset` の境界も確かめます。
