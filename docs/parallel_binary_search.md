---
title: parallel_binary_search
documentation_of: //Algorithm/parallel_binary_search.hpp
---

## 概要

更新が $m$ 個、質問が $q$ 個あるとき、質問ごとに「更新を先頭から何個適用すると、初めて条件が成り立つか」をまとめて求めます（並列二分探索）。更新は $0$ 始まりで、質問 `id` の答えは、更新 $[0,t)$ を適用した後の判定が初めて真になる $t$ です。判定は $t$ について、偽から真へ変わる回数が高々 1 回で、真から偽には戻らない必要があります。常に真、常に偽でも構いません。

- 更新を 1 個も適用しなくても真なら $0$、$m$ 個すべて適用しても偽なら $m+1$ です。
- 答えは質問 ID の順に並べた `std::vector<int>` で返ります。

質問ごとに二分探索すると、判定のたびに更新を最初から適用し直します。この関数は全質問の探索を同時に進め、更新の適用を共有します。使う関数は、データ構造が更新を取り消せるかで選びます。

| 構造 | 使う関数 | 構造の扱い |
| --- | --- | --- |
| 経路圧縮つきの [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) や [FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) のように、初期化して更新を入れ直す | `parallel_binary_search` | 各ラウンドの先頭で `reset` が初期状態にする。終了時の状態は保証しない |
| [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html) のように、更新を新しい順に取り消せる | `parallel_binary_search_rollback` | 呼ぶ前に初期状態にしておく。正常終了時にその状態へ戻る |

取り消せない構造は通常版です。取り消せる構造でも、`reset` が軽いなら通常版で足ります。巻き戻し版は `reset` が要らず、質問のない部分木の探索とそこでの更新の再適用を省けますが、履歴を持つ構造は 1 操作が重くなりがちです。どちらが速いかは入力次第で、`benchmarks/parallel_binary_search.cpp` が時刻ごとのバケットを使う素朴な版も含めて実行時間を比較します。

C++17 以上が必要です。

## 使用例

更新は辺の追加、質問は 2 頂点の連結判定です。辺 `i` は $t=i+1$ 本目で加わります。リポジトリのルートで `g++ -std=c++17 -I. main.cpp` のようにコンパイルします。

```cpp
#include "Algorithm/parallel_binary_search.hpp"
#include "DataStructure/RollbackUnionFind.hpp"
#include "DataStructure/UnionFind.hpp"
#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

int main() {
    // 頂点 0..4。更新数 m = 3、質問数 q = 5。
    const std::vector<std::pair<int, int>> edge = { {0, 1}, {2, 3}, {1, 2} };
    const std::vector<std::pair<int, int>> query = { {0, 1}, {0, 3}, {2, 2}, {0, 4}, {2, 3} };
    const int n = 5, m = int(edge.size()), q = int(query.size());

    auto print = [](const std::vector<int>& ans) {
        for (int t : ans) std::cout << t << ' ';
        std::cout << '\n';
    };

    // 通常版: 各ラウンドの先頭で reset が構造を初期状態にする。
    UnionFind uf(n);
    print(parallel_binary_search(m, q,
        [&] { uf.reset(); },
        [&](int i) { uf.merge(edge[i].first, edge[i].second); },
        [&](int id) { return uf.same(query[id].first, query[id].second); }));  // 1 3 0 4 2

    // 巻き戻し版: 初期状態（辺なし）で呼ぶ。終了時にその状態へ戻る。
    RollbackUnionFind history(n);
    print(parallel_binary_search_rollback(m, q,
        [&](int i) { history.merge(edge[i].first, edge[i].second); },
        [&](int id) { return history.same(query[id].first, query[id].second); },
        [&] { return history.snapshot(); },
        [&](std::size_t t) { history.rollback(t); }));  // 1 3 0 4 2
    std::cout << history.snapshot() << ' ' << history.component_count() << '\n';  // 0 5
}
```

答えは質問 ID の順で、どちらの版も `1 3 0 4 2` です。最後の行は、巻き戻し版の終了後に履歴の時刻が $0$、成分数が $5$ の初期状態へ戻っていることを表します。

| id | 質問 | 答え | 意味 |
| --- | --- | --- | --- |
| 0 | $(0,1)$ | 1 | 辺 0 だけで連結 |
| 1 | $(0,3)$ | 3 | 3 本すべてが必要 |
| 2 | $(2,2)$ | 0 | 同じ頂点なので、更新前から成立（初期成立） |
| 3 | $(0,4)$ | 4 | 頂点 4 は孤立のまま。$m+1$ は最後まで不成立 |
| 4 | $(2,3)$ | 2 | 辺 1 まで（2 本）で連結 |

次の例は、更新をまとめて適用する `apply(l, r)` と、適用済みの更新数 `t` を受け取る `check(id, t)` です。更新 `i` は合計に `delta[i]` を足し、合計が `need[id]` 以上になる最小の $t$ を求めます。合計は $t=0,1,\ldots,5$ で $0,3,4,8,9,14$ です。

```cpp
#include "Algorithm/parallel_binary_search.hpp"
#include <iostream>
#include <vector>

int main() {
    const std::vector<int> delta = {3, 1, 4, 1, 5};
    const std::vector<int> need = {9, 0, 15, 4, 14};
    long long sum = 0;
    const auto ans = parallel_binary_search(int(delta.size()), int(need.size()),
        [&] { sum = 0; },
        [&](int l, int r) { for (int i = l; i < r; ++i) sum += delta[i]; },  // 更新 [l, r)
        [&](int id, int /*t*/) { return sum >= need[id]; });  // t は適用済みの更新数
    for (int t : ans) std::cout << t << ' ';  // 4 0 6 2 5
    std::cout << '\n';
}
```

`need[1] = 0` は更新前から成立して $0$、`need[2] = 15` は最大の合計 $14$ でも足りず $m+1=6$ です。

## 操作早見表

```cpp
template<class Reset, class Apply, class Check>
std::vector<int> parallel_binary_search(int m, int q, Reset&& reset, Apply&& apply, Check&& check);

template<class Apply, class Check, class Snapshot, class Rollback>
std::vector<int> parallel_binary_search_rollback(int m, int q, Apply&& apply, Check&& check,
                                                 Snapshot&& snapshot, Rollback&& rollback);
```

どちらも `[[nodiscard]]` です。返り値 `ans` は長さ $q$ で、`ans[id]` は更新 $[0,t)$ を適用した後の判定が初めて真になる $t$ です。判定を $f_{id}(t)$ とすると、$f_{id}(t)$ が真になる最小の $t\in[0,m]$ で、なければ $m+1$ です。

| 答え | 意味 |
| --- | --- |
| $0$ | 更新なしで成立 |
| $1\le t\le m$ | 更新 $0,\ldots,t-1$ を適用して初めて成立 |
| $m+1$ | 更新をすべて適用しても不成立 |

| 引数 | 内容 |
| --- | --- |
| `m` | 更新の個数。更新は $0,\ldots,m-1$。$0\le m<$ `INT_MAX` |
| `q` | 質問の個数。質問 ID は $0,\ldots,q-1$。$q\ge0$ |
| `reset()` | 通常版のみ。構造を更新なしの初期状態にする |
| `apply(i)` | 更新 `i` を適用する |
| `apply(l, r)` | 更新 $l,\ldots,r-1$ をまとめて適用する。$l<r$ のときだけ呼ばれる |
| `check(id)`, `check(id, t)` | 更新 $[0,t)$ を適用した状態で、質問 `id` の条件が成り立つか。`bool` に変換できる値を返す。$0\le t\le m$ |
| `snapshot()` | 巻き戻し版のみ。現在の状態を表す値を返す。ムーブできる型なら何でもよい |
| `rollback(token)` | 巻き戻し版のみ。`snapshot()` の返り値を右辺値で受け取り、その時点の状態へ戻す |

`apply` と `check` は、1 引数で呼べるなら 1 引数の形（`apply(i)`、`check(id)`）が優先されます。2 引数の形を使うときは、2 引数でしか呼べない関数にしてください。`auto...` を受ける関数や 2 番目の引数に既定値がある関数は、1 引数の形として扱われます。`rollback` は右辺値で呼ばれるので、値渡しか `const` 参照で受けてください。

### 通常版の呼び出し規則

- 各ラウンドの先頭で `reset()` を呼び、そのラウンドでは更新を $0$ 番から順に、途中で `check` を挟みながら適用します。`check(id, t)` が呼ばれるとき、直近の `reset()` 以降にちょうど更新 $[0,t)$ が適用されています。
- `reset` は初期状態をすべて作ります。最初から存在する辺などは `reset` の中で入れてください。呼び出し前に構造を用意する必要はありません。
- 終了時の構造の状態は保証しません。再利用するときは自分で初期化してください。

### 巻き戻し版の呼び出し規則

- 呼ぶ前に、構造を更新なしの初期状態にしておきます。最初から存在する辺などは呼ぶ前に入れます。`reset` はありません。
- `check(id, t)` が呼ばれるとき、構造は初期状態に更新 $[0,t)$ を適用した状態です。
- `snapshot()` は更新を適用する前に呼ばれ、`rollback(token)` は新しい `token` から順に（入れ子の順に）呼ばれます。更新を適用していなくても呼ばれることがあるので、変更がなければ何もしない実装にしてください。
- 正常に終了すると、構造は呼ぶ前の状態に戻ります。コールバックが例外を送出して中断したときは、復元しません。

### 共通の注意

- `check` は論理的な状態を変えない関数にしてください。同じ状態で質問ごとに何度も呼ばれ、通常版ではその後も更新を続け、巻き戻し版ではその後に `rollback` で戻ります。状態を変えると、後の判定や復元が狂います。`UnionFind` の `same` が行う経路圧縮のように、答えが変わらない内部の整理は問題ありません。ただし、巻き戻し版で使う構造は、読むだけで内部を書き換えるものを避けてください（`RollbackUnionFind` は経路圧縮をしないので使えます）。
- `check` の呼び出し順は質問 ID の昇順とは限りません。`apply(l, r)` の区間の切り方も未規定ですが、更新 $[0,l)$ が適用済みの状態で呼ばれ、$[l,r)$ を足します。`apply` は同じ更新を何度も呼ぶことがあるので、呼び出し回数に依存する処理は書かないでください。
- 判定が単調でないときの答えは保証しません（例外は投げません）。

## 制約と計算量

### 制約と例外

- $0\le m<$ `INT_MAX`（答え $m+1$ が `int` に収まるため）、$q\ge0$ です。$m<0$、$m=$ `INT_MAX`、$q<0$ のときは、コールバックを呼ぶ前に `std::invalid_argument` を送出します。この検査は $q=0$ でも行います。
- $q=0$ なら空の `std::vector<int>` を返し、コールバックは 1 度も呼びません。
- $m=0$ で $q\ge1$ なら更新がありません。通常版は `reset()` を 1 回呼び、巻き戻し版は `check` だけを各質問 1 回呼んで判定します。答えは $0$（成立）か $1=m+1$（不成立）です。`apply`、`snapshot`、`rollback` は呼ばれません。
- コールバックが送出した例外はそのまま伝わります。

### 計算量

$L=\lceil\log_2(m+2)\rceil$ とします。ラウンド（巻き戻し版では再帰の深さ）は高々 $L$ です。

| 項目 | 通常版 | 巻き戻し版 |
| --- | --- | --- |
| 判定（`check`）の回数 | 各質問で高々 $L$ 回、全体で高々 $qL$ 回 | 同左 |
| 更新の適用（`apply(i)` の回数、または `apply(l, r)` の区間長の合計） | 各ラウンドで高々 $m$ 個。全体で $O(mL)$ | 各階層で $O(m)$ 個。全体で $O(mL)$ |
| 初期化・履歴の操作 | `reset` が高々 $L$ 回 | `snapshot` と `rollback` が同じ回数ずつ、高々 $\min(m+1,qL)$ 回。適用した更新はすべて一度ずつ取り消される |
| ID の分割など | 全体で $O(qL)$ | 同左 |

確定した質問のために更新を進めることはありません。巻き戻し版は質問のない部分木を探索せず、そこでの再適用も省きます。ただし、後の判定に必要な先頭からの更新自体は省けません。質問が 1 件なら、更新の長さの合計は $O(m)$ です。通常版は質問が少なくても、各ラウンドで先頭から進め直します。

総時間は、判定回数 $\times$ `check` の 1 回のコスト、更新の長さの合計 $\times$ `apply` の 1 更新のコスト、`reset` 回数 $\times$ `reset` のコスト、$O(qL)$ の合計です。巻き戻し版では `reset` の代わりに、`snapshot` と `rollback` の各呼び出しの実コストの合計が加わります。`apply(l, r)` のコストが区間の長さに比例しない場合も、各呼び出しの実コストを合計してください。たとえば `UnionFind` の通常版なら `reset` が $O(n)$ なので、$O(nL)$ が加わります。

メモリは次のとおりです。

- 通常版は $O(q)$ です。質問 ID の配列 2 本、候補区間の境界、答えだけで、時刻ごとのバケットは作らないので、$m$ には依存しません。$m$ が $10^9$ のように大きくても、`apply(l, r)` で区間を一度に進められれば使えます。
- 巻き戻し版は $O(q+\log(m+2))$ です。質問 ID の配列 2 本と答えが $O(q)$、再帰の深さが $O(\log(m+2))$ で、各階層が `token` を 1 個ずつ持ちます（`token` 1 個の大きさは除く）。
- 利用側の構造と履歴は、上の見積もりに含めません。巻き戻し版では、更新を最大 $m$ 個積んだ状態まで進むことがあり、履歴もその長さまで伸びます。`RollbackUnionFind` が記録するのは成功した併合だけなので、履歴は頂点数以下です。

## アルゴリズム

質問ごとに、答えの候補区間 $[lo,hi]$ を持ちます。最初は $[0,m+1]$ です。中点 $mid=lo+\lfloor(hi-lo)/2\rfloor$ で更新 $[0,mid)$ を適用して判定し、真なら $[lo,mid]$、偽なら $[mid+1,hi]$ に絞ります。$hi=lo+1$ になったら $lo$ だけを判定して、真なら $lo$、偽なら $hi$ に確定します。$m+1$ は番兵なので、$t=m+1$ を判定することはありません。

質問ごとに独立に状態を作り直すと、判定のたびに更新を先頭から適用し直します。そこで、同じラウンドや同じ部分木の質問が、すでに進めた状態を共有するように、ID の分割と更新の共有を次のように行います。

- **通常版**: 同じ候補区間の質問 ID を配列上で連続させ、区間の先頭だけに区間と終端の位置を記録します。候補区間は互いに素で左から並ぶので、中点も左から増えます。1 ラウンドで更新を先頭から 1 回進めるだけで、全区間の中点で判定できます。判定後は一時配列へ、真の ID を左、偽の ID を右にまとめて書き、ラウンドごとに配列を入れ替えます。時刻ごとにバケットを作らないので、領域は $O(q)$ です。
- **巻き戻し版**: 候補区間を再帰で分割します。入るときは更新 $[0,t)$ を適用した状態で、`snapshot()` を取ってから中点まで進め、ID を真偽で分けます。偽側の区間 $[mid+1,hi]$ は中点より後なので、進めた状態のまま先に再帰します（右側先行）。戻ったら `rollback` で $t$ の状態に戻し、真側の区間 $[lo,mid]$ を処理します。右部分木の全質問が共有するのは、親が中点まで進めた $[0,mid)$ の状態です。右部分木の中でさらに進めた更新は、その下の部分木ごとに扱われます。ID 配列は 2 本を交互に使います。右側の再帰は自分の範囲しか書き換えないので、左側の ID は壊れません。

## Verify

- `tests/verify/parallel_binary_search/agc002_d.test.cpp`（[AtCoder AGC 002 D](https://atcoder.jp/contests/agc002/tasks/agc002_d)）: 辺を先頭から $t$ 本使うとき、2 人の出発点の連結成分の和集合が $z$ 頂点以上になる最小の $t$ を、巻き戻し版と `RollbackUnionFind` で求めます。`check` は `root` と `size` で和集合の大きさを調べます。
- `tests/verify/parallel_binary_search/range_kth_smallest.test.cpp`（[Library Checker: Range Kth Smallest](https://judge.yosupo.jp/problem/range_kth_smallest)）: 値の小さい順に、同じ値の位置をまとめて 1 つの更新とし、通常版と `FenwickTree` で、区間内の個数が $k$ を超える最小の $t$ を求めます。`apply(l, r)` は、同じ値をまとめたグループ $[l,r)$ に属する位置を一度に足します。1 回の呼び出しで複数の値のグループを扱うこともあります。答え $t$ の値は、$t$ 番目に小さい異なる値です。
- 回帰テスト `tests/parallel_binary_search.cpp`: 空の質問と不正な引数でコールバックに触れないことを確かめます。判定が $t\ge$ 目標値の問題で、$m=0,\ldots,257$ と $m=$ `INT_MAX - 1` について、両方の版の答えが目標値と一致すること、判定回数とラウンド数が $L$ 以下であること、更新が先頭から連続して適用されること、巻き戻し版が終了後に初期状態へ戻ることを調べます。ほかに、乱数の辺列で全頂点対の初めて連結する時刻を、`UnionFind` と `RollbackUnionFind`（最初から存在する辺つき）で素朴な計算と照合します。区間和が閾値以上になる最小の時刻も同様に調べます。
