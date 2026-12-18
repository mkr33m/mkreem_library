---
title: MoWithUpdates
documentation_of: //Algorithm/MoWithUpdates.hpp
---

## 概要

一点代入と区間クエリが混ざった列を、オフラインで処理します。初期配列を渡し、`add_update(i, value)` で代入、`add_query(l, r)` で区間クエリを登録します。各クエリには、それより前に登録した更新だけが反映されます。ID は登録順（クエリだけ）に $0$ から振られます。

更新がなければ [Mo](https://mkr33m.github.io/mkreem_library/Algorithm/Mo.hpp.html) で足ります。追加のみで削除できない集計には使えません。

添字は 0-indexed、区間は半開区間 $[l,r)$ です。

## 使用例

```cpp
#include <cassert>
#include <vector>
#include "Algorithm/MoWithUpdates.hpp"

int main() {
    std::vector<long long> a{1, 2, 3, 4};
    long long sum = 0;
    // コールバックは添字と、その時点の値を受け取る。
    MoWithUpdates mo(a,
                     [&](int, long long x) { sum += x; },
                     [&](int, long long x) { sum -= x; });
    mo.add_query(0, 4);     // ID 0: 1 + 2 + 3 + 4
    mo.add_update(1, 10);   // a[1] = 10
    mo.add_query(0, 4);     // ID 1: 1 + 10 + 3 + 4
    mo.add_query(1, 3);     // ID 2: 10 + 3
    mo.add_update(2, 0);    // a[2] = 0
    mo.add_query(1, 3);     // ID 3: 10 + 0
    assert(mo.solve_all([&] { return sum; }) == (std::vector<long long>{10, 18, 13, 10}));
    assert(sum == 0);       // 終了時は空に戻る。
    assert(a[1] == 2);      // 渡した配列は変更されない。
}
```

## API 早見表

| 操作 | 内容 |
| --- | --- |
| `MoWithUpdates(initial, add, del)` | 初期配列 `std::vector<T>` を保持する。`add(i, value)`、`del(i, value)`。 |
| `add_query(l, r)` | $0\le l\le r\le N$ の $[l,r)$ を登録。ここまでの更新が反映される。 |
| `add_update(i, value)` | $0\le i<N$。`a[i]` に `value` を代入する。 |
| `reserve(q, u)` | クエリ数 $q$、更新数 $u$ の領域を確保。$u$ は省略可。 |
| `size()` / `empty()` | クエリの登録数 / クエリが空か。 |
| `clear()` | 登録済みのクエリと更新を消す。初期配列は残る。 |
| `set_block_size(b)` | ブロック幅。$0$（既定）で自動。 |
| `solve(output)` | 各クエリの時点の配列と区間で `output(id)` を呼ぶ。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。 |

## 制約・計算量・注意点

- `add_update` は加算ではなく代入です。同じ添字への連続した代入も扱えます。
- コールバックの `value` は、その添字の現在の値です。区間内の添字が更新されると、旧値で `del(i, old)`、新値で `add(i, new)` の順に呼びます。区間外なら呼びません。
- 追加と削除はどちらの端にも起こります。`del` は `add` を打ち消すもので、順序に依存しない集計にしてください。
- 集計は空から始まり、`solve` の終了時にも空に戻ります。`solve` ごとに初期配列から再計算するので、続けて何度でも実行できます。
- クエリが $0$ 個なら、更新があっても `solve` は何もしません。
- 範囲は `assert` で検査します（`NDEBUG` では無効）。
- `T = bool`（`std::vector<bool>`）も使えます。
- `solve_all` の戻り値の要素型は、`get()` の戻り値型から参照と最上位の `const`・`volatile` を除いた型（`std::decay_t<decltype(get())>`）です。既定構築と代入ができない型は一時的に `std::optional` を使います。

### ブロック幅と計算量

$N$ を列長、$Q$ をクエリ数、$U$ を更新数とします。ブロック幅 $B$ のとき、端の移動は $O(Q\min(B,N)+N(1+N/B))$ 回、時刻の移動は $O(U(1+N/B)^2)$ 回です。時刻の式は、手動で $B>N$ を指定した場合も成り立ちます。

自動幅は、$Q>0$ のとき次の実数 $b$ を $[1,\max(1,N)]$ に収め、小数点以下を切り捨てた値です。

$$b=\max\left(\frac{N}{\sqrt Q},\ \sqrt[3]{\frac{N^2U}{Q}}\right)$$

$U=0$ なら $b=N/\sqrt Q$ になり、通常の Mo と同じです。$N,Q,U$ が同程度なら $B\approx N^{2/3}$ で、全体は $O(N^{5/3})$ 回のコールバックです。$Q=0$ のときは `solve` が何もしないので、幅は使いません。

並べ替えは比較ソートで $O(Q\log (Q+1))$ です。`solve` のたびに初期配列 $N$ 個と更新列 $U$ 個の `T` をコピーするので、このコピーに $O(N+U)$ 回分の `T` のコピーが必要です。更新 1 回の反映では `T` の交換を 1 回行い、区間内の添字なら `add` と `del` を合わせて高々 2 回呼びます。空間は $O(N+Q+U)$ です。
