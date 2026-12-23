---
title: RollbackMo
documentation_of: //Algorithm/RollbackMo.hpp
---

## 概要

区間への追加はできるが削除ができない集計（区間最小値など）を、オフラインでまとめて処理します。状態を保存して巻き戻すことで削除の代わりにします。`change(i)` で添字を 1 個反映し、`save()` で状態の控え（トークン）を返し、`rollback(token)` でその状態へ戻します。ID は登録順に $0$ から振られます。

`change` を添字 1 個ずつでなく半開区間 $[l,r)$ でまとめて受け取る `solve_batch(output)` もあります。区間の集計を累積和やブロック分割で定数時間に近い時間で反映できるときに使います。`Add` / `Delete` のどちらも、`solve` と同じく終了時には開始状態へ戻ります。

削除ができる集計なら [Mo](https://mkr33m.github.io/mkreem_library/Algorithm/Mo.hpp.html) の方が `save`・`rollback` が不要で簡単に書けます。速さは集計とクエリ次第で、どちらが速いとは言い切れません。一点更新があるなら [MoWithUpdates](https://mkr33m.github.io/mkreem_library/Algorithm/MoWithUpdates.hpp.html) です。

添字は 0-indexed、区間は半開区間 $[l,r)$ です。

## 使用例

```cpp
#include <algorithm>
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

    // solve_batch: change(l, r) は非空の [l, r) をまとめて受け取る。Delete と累積和で区間和。
    std::vector<int> prefix(a.size() + 1, 0);
    for (int i = 0; i < (int)a.size(); ++i) prefix[i + 1] = prefix[i] + a[i];
    int total = 15;
    RollbackMo batch((int)a.size(),
                     [&](int l, int r) { total -= prefix[r] - prefix[l]; },
                     [&] { return total; },
                     [&](int saved) { total = saved; },
                     RollbackMode::Delete);
    batch.add_query(1, 4);
    batch.add_query(0, 5);
    batch.add_query(5, 5);
    std::vector<int> result(batch.size());
    batch.solve_batch([&](int id) { result[id] = total; });
    assert(result == (std::vector<int>{7, 15, 0}));
    assert(total == 15);
}
```

区間最小値を `solve_batch` で解く実例は [staticrmq](https://mkr33m.github.io/mkreem_library/tests/verify/mo/staticrmq.test.cpp.html) にあります。幅 32 の小ブロックごとに前方・後方最小値を用意し、`change(l, r)` で区間をまとめて反映しています。

## API 早見表

| 操作 | 内容 |
| --- | --- |
| `RollbackMo(n, change, save, rollback, mode)` | 列長 $n\ge0$。`mode` は `RollbackMode::Add`（既定）か `Delete`。 |
| `change(i)` | `Add` では $i$ を追加、`Delete` では $i$ を削除する（`solve` / `solve_all` 用）。 |
| `change(l, r)` | `Add` では $[l,r)$ を追加、`Delete` では削除する（`solve_batch` 用）。呼ばれるのは $l<r$ の非空区間だけ。 |
| `save()` | 現在の状態を表す任意の型の値を返す。 |
| `rollback(token)` | `save()` が返した値の時点の状態へ戻す。 |
| `add_query(l, r)` | $0\le l\le r\le n$ の $[l,r)$ を登録。ID は重複を含めて登録順。 |
| `reserve(q)` | クエリ数の領域を確保。 |
| `size()` / `empty()` | 登録数 / 空か。 |
| `clear()` | 登録済みのクエリを消す。 |
| `set_block_size(b)` | ブロック幅。$0$（既定）で自動。 |
| `solve(output)` | 各クエリの区間が反映された状態で `output(id)` を呼ぶ。 |
| `solve_batch(output)` | `solve` と同じだが、`change(l, r)` を区間単位で呼ぶ。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。`change(i)` を使う。 |

## 制約・計算量・注意点

- 開始状態は `Add` なら空、`Delete` なら全体です。`solve` / `solve_batch` / `solve_all` はこの状態で呼ぶ必要があり、終了時にも開始状態へ戻るため、続けて何度でも実行できます。
- `Add` の `change` は区間の左右どちらの端にも追加されます。順序に依存しない集計にしてください。`Delete` も同様に、削除は左右どちらの端でも起こります。
- `change` の引数の形は、呼ぶ API で決まります。`solve` / `solve_all` は `change(i)`、`solve_batch` は `change(l, r)` です。1 つのオブジェクトで両方を使うなら、両方の呼び方を受け付ける関数オブジェクトにします。
- `solve_batch` の `change(l, r)` は、いまの状態に含まれていない（`Delete` ならまだ残っている）添字だけからなる非空の $[l,r)$ で呼ばれます。区間内の処理順は決まっていないので、順序に依存しない書き方にしてください。
- `save` と `rollback` は入れ子の順（後に保存した状態から先に戻す）で呼ばれます。`rollback` は保存した時点から `change` を呼んだだけの状態に対して呼ばれるので、変更履歴の長さや集計値をそのまま控えにできます。`save()` の戻り値は `std::move` して `rollback` に渡されます。
- ブロック内に収まるクエリや空区間も処理されます。
- 左端が同じブロックで右端も同じクエリは、右端側の一時変更を共有し、左側だけを積み増しながら連続して答えます。その後で 1 回 `rollback` します。`Add` は左端の降順、`Delete` は昇順に進みます。
- `Delete` では、左端が小さいブロックから順に、ブロックの手前までを削除したまま使い回します。このため途中のブロックの `rollback` ではそこまで戻さず、全体の状態へ戻るのは `solve` の最後の `rollback` です。`save` は最初にも 1 回呼ばれます。
- `add_query` の範囲は `assert` で検査します（`NDEBUG` では無効）。
- `output(id)` と `get()` は、集計状態を変更しないか、呼び出し中に元へ戻してください。直後の `change` / `rollback` は、呼び出し前の状態を前提にします。
- `solve_all` の戻り値の要素型は `std::decay_t<decltype(get())>` です。既定構築またはムーブ代入のどちらかができない型は、一時的に `std::optional` を経由して結果を集めます。
- ブロック幅は、自動（既定）では登録したクエリから決まります。左端の最小値・最大値を $L_{\min},L_{\max}$、右側で動く長さの最大値を $M$（`Add` は $\max(r-l)$、`Delete` は $\max(N-r)$）として、
  $$B=\max\left(1,\left\lfloor\sqrt{\frac{\min(N^2,\ 2(L_{\max}-L_{\min})M)}{Q}}\right\rfloor\right)$$
  です。左端が狭い範囲に集まるときや区間が短いときは、より小さい幅になります。上界は $B\le\max(1,\lfloor N/\sqrt Q\rfloor)$ で、従来の幅と同じです。
- `set_block_size(b)` で指定した $b>0$ はそのまま使います（$b=0$ は自動）。左端がブロックごとに分かれ、ブロック内では `Add` が右端の昇順、`Delete` が降順で処理されます。

### 計算量

$Q$ をクエリ数、$C_c$ を `change` 1 回、$C_s$ を `save` と `rollback` 1 回の計算量とします。

- 並べ替えは、$Q<4096$ の小さいときは比較ソートで $O(Q\log (Q+1))$、$Q\ge4096$ では固定長の基数ソートで $O(Q)$ です。空間は $O(Q)$ です。
- 反映する添字の延べ数（`change(i)` の呼び出し回数）は、右側がブロックごとに $O(N)$、左側がクエリごとに $O(B)$ で、合計 $O(N(1+N/B)+QB)$ です。`Delete` の左側の使い回しは全体で $O(N)$ です。自動幅なら $O(N\sqrt Q+Q)$ です。
- `solve_batch` の `change(l, r)` の呼び出しは $O(Q)$ 回で、区間の長さの総和は上の延べ数と同じです。
- `save` と `rollback` は同じ回数で、クエリのあるブロックごとに 1 回、同じブロックかつ同じ右端の組ごとに 1 回、さらに `Delete` は $Q>0$ のときだけ全体用に 1 回です。いずれも $O(Q)$ 回（高々 $2Q+1$ 回）で、`solve_batch` でも同じです。
- `output` / `get` は各クエリで 1 回呼ばれ、1 回の計算量を $C_o$ とします。`solve_all` では $C_o$ に `get()` と結果の格納（`std::optional` を経由する場合はその移動も）を含めます。
- 全体は $O((N\sqrt Q+Q)\,C_c+Q\,C_s+Q\,C_o)$ に並べ替えの時間を加えたものです（自動幅）。`solve_batch` では、`change(l, r)` 1 回の計算量を $C_c$ とし、$O(Q)$ 回の呼び出しとして数えられます。
- $Q=0$ なら `solve` / `solve_batch` / `solve_all` は何もせず、`save` も呼びません。
