---
title: Mo
documentation_of: //Algorithm/Mo.hpp
---

## 概要

変更のない配列に対する区間クエリを、オフラインでまとめて処理します。区間の端に添字を追加・削除する処理を書くと、クエリを並べ替えて区間を少しずつ動かし、各クエリの区間に達したところで `output(id)` を呼びます。ID は登録順に $0$ から振られます。

| 状況 | 使うもの |
| --- | --- |
| 追加・削除がどちらの端でも同じ処理でよい | 2 コールバック `Mo(n, add, del)` |
| 左右で処理が異なる、または端の向きが必要 | 4 コールバック `Mo(n, al, ar, dl, dr)` |
| 追加だけできて削除できない（最小値など） | [RollbackMo](https://mkr33m.github.io/mkreem_library/Algorithm/RollbackMo.hpp.html) |
| 一点更新が混ざる | [MoWithUpdates](https://mkr33m.github.io/mkreem_library/Algorithm/MoWithUpdates.hpp.html) |
| 木上のパスに対するクエリ | [TreeMo](https://mkr33m.github.io/mkreem_library/Algorithm/TreeMo.hpp.html) |

添字は 0-indexed、区間は半開区間 $[l,r)$ です。

## 使用例

```cpp
#include <cassert>
#include <vector>
#include "Algorithm/Mo.hpp"

int main() {
    std::vector<int> a{1, 2, 1, 3};

    // 2 コールバック: 区間内の異なる値の個数。
    std::vector<int> freq(4);
    int distinct = 0;
    Mo mo((int)a.size(),
          [&](int i) { if (freq[a[i]]++ == 0) ++distinct; },
          [&](int i) { if (--freq[a[i]] == 0) --distinct; });
    mo.add_query(0, 3);  // ID 0: {1, 2, 1}
    mo.add_query(1, 4);  // ID 1: {2, 1, 3}
    assert(mo.solve_all([&] { return distinct; }) == (std::vector<int>{2, 3}));
    assert(mo.get_order().size() == 2);
    mo.reset();          // 通常の solve は最後の状態を残す。再実行前に空へ戻す。
    assert(distinct == 0);

    // 4 コールバック: 追加左・追加右・削除左・削除右。ここでは区間和。
    long long sum = 0;
    auto add = [&](int i) { sum += a[i]; };
    auto del = [&](int i) { sum -= a[i]; };
    Mo mo4((int)a.size(), add, add, del, del);
    mo4.set_order(MoOrder::Snake);
    mo4.set_block_size(2);
    mo4.add_query(1, 3);  // 2 + 1
    mo4.add_query(0, 4);  // 1 + 2 + 1 + 3
    assert(mo4.solve_all([&] { return sum; }) == (std::vector<long long>{3, 7}));
    mo4.reset();
    assert(sum == 0);
}
```

## API 早見表

| 操作 | 内容 |
| --- | --- |
| `Mo(n, add, del)` | 列長 $n\ge0$。左右の端で同じ `add(i)`、`del(i)` を使う。 |
| `Mo(n, al, ar, dl, dr)` | 追加左・追加右・削除左・削除右。いずれも `f(i)`。 |
| `add_query(l, r)` | $0\le l\le r\le n$ の $[l,r)$ を登録。ID は重複を含めて登録順。 |
| `reserve(q)` | クエリ数の領域を確保。 |
| `size()` / `empty()` | 登録数 / 空か。 |
| `clear()` | 登録済みのクエリを消すだけ。集計状態は変えない。 |
| `set_order(kind)` | `MoOrder::Auto`（既定）、`Snake`、`Hilbert`、`Morton`。 |
| `set_block_size(b)` | `Snake` の幅。$0$（既定）で自動。 |
| `set_move_cost(l, r)` | 左端・右端の移動コスト（整数、$0$ 以上）。追加と削除に同じ値。 |
| `set_move_cost(al, ar, dl, dr)` | 追加左・追加右・削除左・削除右のコストを個別に指定。 |
| `set_start_from_first(true)` | 最初のクエリの端に置いた空区間から始める。既定は $[0,0)$。 |
| `build()` | 処理順を計算する。結果は保持され、設定やクエリを変えると無効になる。 |
| `get_order()` | `build` 済みの処理順（クエリ ID の列）への参照。再構築で変わるため、残すならコピーする。 |
| `get_move_count()` | 初期区間から全クエリを辿る端の移動回数（コスト重みなし）。 |
| `solve(output)` | `output(id)` を処理順に呼ぶ。4 要素ずつ展開。 |
| `solve_unrolled<K>(output)` | 展開数 $K\in\{1,2,4,8\}$ を指定する。`solve` は $K=4$。 |
| `solve_batch(output)` | 区間単位のコールバック（下記）で動かす。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。 |
| `reset()` | 最後の区間を削除左の要素単位呼び出しで空にする。 |
| `reset_batch()` | `solve_batch` 用。削除左の区間呼び出し 1 回で空にする。 |

### 要素単位と区間単位

`solve` と `solve_unrolled` は要素ごとに `f(i)` を呼びます。呼ぶ順序は次のとおりです。

- 追加左は `i` が降順、追加右は昇順。
- 削除左は昇順、削除右は降順。

`solve_batch` では 4 つのコールバックを `f(l, r)`（半開区間 $[l,r)$、$l<r$ のときだけ）で呼びます。区間の中を処理する向きはコールバックが決めます。左追加と右削除は $r-1$ から $l$ へ、右追加と左削除は $l$ から $r-1$ へ走査すると、要素単位の呼び出しと同じ向きになります。2 コールバック形式では追加と削除を `f(l, r)` の形で書き、左右に同じものを使います。`solve_batch` で動かしたら `reset_batch()`、それ以外なら `reset()` を使ってください。

## 制約・計算量・注意点

- 型の推論に C++17 が必要です。コールバックは move-only でも構いません。2 コールバック形式では、追加・削除ともに区間のどちらの端にも起こるため、順序に依存しない集計にしてください。4 コールバック形式では、追加左は常に現在の左端の直前、追加右は右端の直後、削除左・削除右は現在の端の要素が対象です。
- 移動は先に広げてから縮めます。区間外の添字を削除することはなく、空区間や離れた区間の間でも同じです。初期区間 $[0,0)$ から $l>0$ の区間へ進むときは、いったん $[0,r)$ まで広げてから左を削除します。先頭のクエリが遠いときは `set_start_from_first(true)` が有効です。
- `add_query` の範囲は `assert` で検査します（`NDEBUG` では無効）。
- `solve` 系は集計状態を片付けません。もう一度実行する前に `reset()` / `reset_batch()` を呼ぶか、自分で集計を空に戻してください。`solve_all` も同様です。`clear()` は状態に触れないので、`clear` の後でも `reset()` で最後の区間を片付けられます。
- `solve_all` の戻り値の要素型は `get()` の型です。既定構築と代入ができない型は一時的に `std::optional` を使います。
- 幅 $0$ は自動選択で、$B=\max(1,\lfloor N/\sqrt Q\rfloor)$ を基準にします。`Hilbert` と `Morton` は幅を使いません。
- 同じ区間のクエリは連続して処理されます。

### 順序の選び方

`Auto` は、クエリから小さな標本を取り、幅・左右の反転・曲線順（`Snake`、`Hilbert`、`Morton`）を比較して選び、並べた後に局所探索で改善するヒューリスティックです。最適性の保証はありません。コスト設定を使い、始点も考慮します。幅を自動にしたときだけ、標本が偏って移動回数が $4N\sqrt Q+Q$ を超える場合に `Snake` へ切り替えます。幅を指定すると `Hilbert` と `Morton` は候補にしません。

明示した `Snake`、`Hilbert`、`Morton` は標本や局所探索を行わず、その順で並べ替えるだけです。前処理は軽い反面、`Auto` より移動回数が増えることがあります。移動回数は `get_move_count()` で確認できます。前処理を含めて時間を比べるときは `build()` を先に呼んでください。

コールバックの重さが追加と削除、左右で違うときは `set_move_cost` を設定すると `Auto` に反映されます。`Snake` の幅選びにも使われますが、`Hilbert` と `Morton` の並びには影響しません。

### 計算量

$Q$ をクエリ数、$C$ をコールバック 1 回の計算量とします。

- 並べ替えは $O(Q\log (Q+1))$（$Q\ge4096$ では基数ソート）で、`Auto` では標本の比較と局所探索の $O(Q)$ が加わります。空間は $O(Q)$ です。
- `Snake` で幅 $B$ のとき、端の移動回数は $O(QB+N^2/B)$ です。自動幅なら $O(N\sqrt Q+Q)$ で、全体は $O((N\sqrt Q+Q)\,C)$ になります。
- `Hilbert` と `Morton` の移動回数は、このページでは保証を述べません。
- $Q=0$ なら `solve` は何もしません。
