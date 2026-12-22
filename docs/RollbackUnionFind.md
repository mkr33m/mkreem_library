---
title: RollbackUnionFind
documentation_of: //DataStructure/RollbackUnionFind.hpp
---

## 概要

併合を新しいものから順に取り消せる Union-Find です。辺を足して再帰に入り、戻るときに外す DFS や分割統治（辺の存在区間を使うオフライン動的連結性、版の木をたどる問題など）に向きます。頂点は $0$ 始まりです。

併合は `merge`・`unite`・`merge_info` で行います。戻したい時点で `snapshot()` により時刻 `t` を控え、あとで `rollback(t)` を呼びます。1 手だけ戻すなら `undo()` です。連結判定は `same(u, v)`、成分のサイズは `size(v)`、成分数は `component_count()` です。経路圧縮をしないので、[UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) の償却 $O(\alpha(N))$ より計算量が大きく、照会は最悪 $O(\log (N+1))$ 時間です。`groups()` や `add_vertex()` などもありません。

| 目的 | 使うもの |
| --- | --- |
| 併合を新しい順に取り消す | `RollbackUnionFind`（このページ） |
| 取り消さない。`groups()` なども使う | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html)。経路圧縮つきで速い |
| 併合は最新にだけ足し、過去の時刻 `t` の状態や、二頂点が初めてつながった時刻を調べる | [PartiallyPersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PartiallyPersistentUnionFind.hpp.html) |
| 過去の版から枝分かれして併合し、版を任意の順に調べる | [PersistentUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentUnionFind.hpp.html)。版の木を先に読めるなら、DFS と `RollbackUnionFind` の方が軽い |
| 頂点間の差（ポテンシャル）も持ち、取り消す | [RollbackPotentializedUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackPotentializedUnionFind.hpp.html) |

## 使用例

上から順に実行したときの出力を、コメントに示します。時刻は併合を呼ぶたびに 1 進み、すでに同じ成分への併合も 1 手と数えます。リポジトリのルートで `g++ -std=c++17 -I. main.cpp` のようにコンパイルします。

```cpp
#include "DataStructure/RollbackUnionFind.hpp"
#include <iostream>

int main() {
    RollbackUnionFind uf(5);                        // 頂点 0..4。時刻 0

    std::cout << uf.merge(2, 0) << '\n';            // 2。同サイズなので u 側の根 2 が残る（時刻 1）
    const auto t = uf.snapshot();                   // 1 を控える
    std::cout << uf.unite(0, 2) << '\n';            // 0。すでに同じ成分。それでも 1 手（時刻 2）
    const auto [keep, gone] = uf.merge_info(1, 2);  // 時刻 3
    std::cout << keep << ' ' << gone << '\n';       // 2 1。大きい成分の根 2 が残り、根 1 を吸収
    std::cout << uf.size(0) << ' ' << uf.component_count() << '\n';  // 3 3

    uf.undo();                                      // 時刻 2。merge_info(1, 2) を取り消す
    std::cout << uf.same(0, 1) << '\n';             // 0
    uf.rollback(t);                                 // 時刻 1。重複した unite(0, 2) の分も戻る
    std::cout << uf.snapshot() << ' ' << uf.size(0) << '\n';  // 1 2

    uf.rollback(0);                                 // 時刻 0。最初の状態
    std::cout << uf.component_count() << '\n';      // 5
    std::cout << uf.undo() << '\n';                 // 0。時刻 0 では何もしない
}
```

再帰の基本形は次のとおりです（`dfs` は自作の関数です）。重複した辺でも `rollback(t)` で足す前に戻るので、併合が成功したかどうかを見る必要はありません。

```cpp
const auto t = uf.snapshot();   // 足す前の時刻を控える
uf.merge(u, v);                 // すでにつながっていてもよい（1 手と数える）
dfs(next);                      // 子の処理
uf.rollback(t);                 // 足す前の状態に戻る
```

## 早見表

$N$ を頂点数とします。併合の「償却」は、履歴（動的配列）の拡張を含みます。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `RollbackUnionFind(n)` | 孤立頂点 $n$ 個、時刻 $0$。`n` の既定は $0$ | $O(n+1)$ |
| `reset(n)` | 頂点数を $n$ にして、孤立頂点・時刻 $0$・履歴なしに戻す | $O(m+n+1)$。$m$ は変更前の頂点数 |
| `reset()` | 頂点数はそのまま、同様に戻す | $O(N+1)$ |
| `vertex_count()` | 頂点数 | $O(1)$ |
| `component_count()` | 成分数（孤立頂点を含む） | $O(1)$ |
| `connected()` | 成分数が $1$ 以下なら `true`。頂点 $0$ 個でも `true` | $O(1)$ |
| `root(v)`、`leader(v)` | $v$ の根 | 最悪 $O(\log (N+1))$ |
| `same(u, v)` | 同じ成分か | 最悪 $O(\log (N+1))$ |
| `size(v)` | $v$ を含む成分の頂点数 | 最悪 $O(\log (N+1))$ |
| `merge(u, v)` | 併合し、併合後の根（`int`）を返す。すでに同じ成分ならその根。1 手 | 償却 $O(\log (N+1))$ |
| `unite(u, v)` | 併合したら `true`、すでに同じ成分なら `false`。1 手 | 償却 $O(\log (N+1))$ |
| `merge_info(u, v)` | `{残る根, 吸収された根}`（`std::pair<int, int>`）。すでに同じ成分なら `{根, -1}`。1 手 | 償却 $O(\log (N+1))$ |
| `snapshot()` | 現在の時刻（`std::size_t`）。併合のたびに 1 進み、巻き戻すと戻る | $O(1)$ |
| `rollback(t)` | 時刻 `t` の状態に戻す。`t <= snapshot()` が前提 | $O(k+1)$。$k$ は取り消す成功した併合の数 |
| `undo()` | 1 手戻して `true`。時刻 $0$ なら何もせず `false` | 最悪 $O(1)$ |

## 計算量と注意点

### 計算量

$k$ を、`rollback` が取り消す成功した併合の数とします。

- サイズで併合し、経路圧縮はしないので、木の高さは $O(\log (N+1))$ です。`root`・`same`・`size` は最悪 $O(\log (N+1))$ 時間です。
- 併合は、2 つの根を求める時間に履歴への追加が加わり、償却 $O(\log (N+1))$ 時間です。
- `undo()` は最悪 $O(1)$、`rollback(t)` は $O(k+1)$ 時間です。重複した併合は履歴に残らないので、$k$ に数えません。
- 履歴は成功した併合の分だけなので、空間は $O(N+1)$ です。重複した併合をいくら繰り返しても増えません。

### 注意点

- `merge`・`unite`・`merge_info` は、結果にかかわらず呼ぶたびに時刻が 1 進みます。すでに同じ成分への併合（`u == v` を含む）も 1 手で、構造は変わらず、履歴にも残りません。`same`・`size` などの照会は時刻を進めません。
- 子の処理が更新を戻して終わるなら、併合 1 回に `undo()` 1 回で戻せます。`unite` が `false` でも `undo()` は 1 回必要で、成功したときだけ呼ぶと時刻がずれます。まとめて戻すときは、足す前に `t = snapshot()` を控えて `rollback(t)` を呼べば、成功した数を数えずに済みます。
- 取り消せるのは新しい併合から順（後入れ先出し）で、古い辺だけを抜くことはできません。
- `snapshot()` の値は状態の控えではなく時刻の番号で、`t` が使えるのは、時刻が `t` 未満に戻るまでです。`rollback(3)` で時刻 $3$ に戻したあと、時刻 $5$ で控えた `s` を使ってはいけません。時刻を再び $5$ 以上まで進めて `rollback(s)` としても、戻るのは新しい分岐の時刻 $5$ で、捨てた分岐は復元できません。時刻が `s` に届いていなければ `assert` 違反です。`reset` も履歴を消します。
- 成分ごとの値は持ちません。必要なら `merge_info` の `{残る根, 吸収された根}` で自前の配列を更新し、戻すときも同じ手数だけ自分で戻します（`rollback`・`undo` は何を戻したかを返しません）。巻き戻すと根も含めてその時刻の状態に戻るので、自前の配列も根の添字のまま元に戻せます。
- 併合で残る根は、サイズの大きい成分の根で、同サイズなら `u` 側です。`merge` が返すのは根で、成否ではありません。根が $0$ のとき `if (uf.merge(u, v))` は併合しても偽になるので、成否は `unite` で見ます。
- 頂点番号は $0\le v<N$ で、範囲外は `assert` で検査するだけです（`NDEBUG` では未定義動作）。`rollback(t)` も `t <= snapshot()` を前提とし、`assert` で検査するだけです。頂点数が負の構築・`reset(n)` は `std::length_error` を投げます。`reset(n)` が投げたときは状態を変えません。時刻が `std::size_t` の最大値のときの併合も `std::length_error` ですが、現実には起こりません。
- `root`・`leader`・`same`・`size` などの照会は、内部を書き換えないので `const` 参照からも呼べます。

## Verify

- [Library Checker: Persistent Unionfind](https://judge.yosupo.jp/problem/persistent_unionfind)（`tests/verify/unionfind_history/rollback.test.cpp`）: 各クエリが指す親の版を頂点とする木を DFS します。版に入るときに `merge` で辺を足し、子孫を処理したあとに `undo()` を 1 回呼びます。すでにつながっている辺でも `merge` は 1 手なので、`undo()` の回数は変わりません。連結判定は `same` で行い、答えはクエリ番号の順に出力します。
- 回帰テスト `tests/unionfind_history.cpp`: 各時点の全頂点の代表元を保存する素朴な状態と、乱数で繰り返した `merge`・`unite`・`merge_info`・`undo`・`rollback` の結果（戻り値、`snapshot()`、根、サイズ、成分数、連結判定）を照合します。4096 頂点を倍々に併合して段階的に巻き戻す場合や、10 万回の重複した併合、`reset` の境界も調べます。
