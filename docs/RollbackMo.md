---
title: RollbackMo
documentation_of: //Algorithm/RollbackMo.hpp
---

## 概要

区間への追加はできるが削除ができない集計（区間最小値など）を、オフラインでまとめて処理します。状態を保存して巻き戻すことで削除の代わりにします。`change(i)` で添字を 1 個反映し、`save()` で状態の控え（トークン）を返し、`rollback(token)` でその状態へ戻します。ID は登録順に $0$ から振られます。

削除ができる集計なら [Mo](https://mkr33m.github.io/mkreem_library/Algorithm/Mo.hpp.html) の方が `save`・`rollback` が不要で簡単に書けます。速さは集計とクエリ次第で、どちらが速いとは言い切れません。一点更新があるなら [MoWithUpdates](https://mkr33m.github.io/mkreem_library/Algorithm/MoWithUpdates.hpp.html) です。

添字は 0-indexed、区間は半開区間 $[l,r)$ です。

## 使用例

```cpp
#include <cassert>
#include <limits>
#include <vector>
#include "Algorithm/RollbackMo.hpp"

int main() {
    const int INF = std::numeric_limits<int>::max();
    std::vector<int> a{5, 2, 4, 1, 3};

    // Add: 空から始め、change(i) は i を追加する。区間最小値。
    int minimum = INF;
    RollbackMo mo((int)a.size(),
                  [&](int i) { minimum = std::min(minimum, a[i]); },
                  [&] { return minimum; },
                  [&](int saved) { minimum = saved; });
    mo.add_query(0, 3);  // {5, 2, 4}
    mo.add_query(1, 5);  // {2, 4, 1, 3}
    mo.add_query(2, 3);  // {4}
    mo.add_query(4, 5);  // {3}
    mo.add_query(3, 3);  // 空区間
    assert(mo.solve_all([&] { return minimum; }) == (std::vector<int>{2, 1, 4, 3, INF}));
    assert(minimum == INF);  // 終了時は開始状態（空）に戻る。

    // Delete: 全体から始め、change(i) は i を削除する。区間和。
    int sum = 15;
    RollbackMo del((int)a.size(),
                   [&](int i) { sum -= a[i]; },
                   [&] { return sum; },
                   [&](int saved) { sum = saved; },
                   RollbackMode::Delete);
    del.add_query(1, 4);  // 2 + 4 + 1
    del.add_query(0, 5);
    del.add_query(5, 5);
    assert(del.solve_all([&] { return sum; }) == (std::vector<int>{7, 15, 0}));
    assert(sum == 15);  // 終了時は開始状態（全体）に戻る。
}
```

## API 早見表

| 操作 | 内容 |
| --- | --- |
| `RollbackMo(n, change, save, rollback, mode)` | 列長 $n\ge0$。`mode` は `RollbackMode::Add`（既定）か `Delete`。 |
| `change(i)` | `Add` では $i$ を追加、`Delete` では $i$ を削除する。 |
| `save()` | 現在の状態を表す任意の型の値を返す。 |
| `rollback(token)` | `save()` が返した値の時点の状態へ戻す。 |
| `add_query(l, r)` | $0\le l\le r\le n$ の $[l,r)$ を登録。ID は重複を含めて登録順。 |
| `reserve(q)` | クエリ数の領域を確保。 |
| `size()` / `empty()` | 登録数 / 空か。 |
| `clear()` | 登録済みのクエリを消す。 |
| `set_block_size(b)` | ブロック幅。$0$（既定）で自動。 |
| `solve(output)` | 各クエリの区間が反映された状態で `output(id)` を呼ぶ。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。 |

## 制約・計算量・注意点

- 開始状態は `Add` なら空、`Delete` なら全体です。`solve` はこの状態で呼ぶ必要があり、終了時にも開始状態へ戻るため、続けて何度でも実行できます。
- `Add` の `change(i)` は区間の左右どちらの端にも追加されます。順序に依存しない集計にしてください。`Delete` も同様に、削除は左右どちらの端でも起こります。
- `save` と `rollback` は入れ子の順（後に保存した状態から先に戻す）で呼ばれます。`rollback` は保存した時点から `change` を呼んだだけの状態に対して呼ばれるので、変更履歴の長さや集計値をそのまま控えにできます。`save()` の戻り値は `std::move` して `rollback` に渡されます。
- ブロック内に収まるクエリや空区間も処理されます。
- `add_query` の範囲は `assert` で検査します（`NDEBUG` では無効）。
- `solve_all` の戻り値の要素型は、`get()` の戻り値型から参照と最上位の `const`・`volatile` を除いた型（`std::decay_t<decltype(get())>`）です。既定構築と代入ができない型は一時的に `std::optional` を使います。
- ブロック幅は、自動（既定）で $Q>0$ のときだけ $B=\max(1,\lfloor N/\sqrt Q\rfloor)$ です。`set_block_size(b)` で指定した $b>0$ はそのまま使います。左端がブロックごとに分かれ、ブロック内では `Add` が右端の昇順、`Delete` が降順で処理されます。

### 計算量

$Q$ をクエリ数、$C_c$ を `change` 1 回、$C_s$ を `save` と `rollback` 1 回の計算量とします。

- 並べ替えは、$Q<4096$ の小さいときは比較ソートで $O(Q\log (Q+1))$、$Q\ge4096$ では固定長の基数ソートで $O(Q)$ です。空間は $O(Q)$ です。
- `change` の呼び出しは、ブロックごとに $O(N)$、クエリごとに $O(B)$ で、合計 $O(N(1+N/B)+QB)$ 回です。自動幅なら $O(N\sqrt Q+Q)$ 回です。
- `save` と `rollback` は、クエリごとに各 1 回、クエリのあるブロックごとに各 1 回で、合わせて $O(Q)$ 回です。
- 全体は $O((N\sqrt Q+Q)\,C_c+Q\,C_s)$ に並べ替えの時間を加えたものです（自動幅）。
- $Q=0$ なら `solve` は何もしません。
