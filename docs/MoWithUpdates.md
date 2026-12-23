---
title: MoWithUpdates
documentation_of: //Algorithm/MoWithUpdates.hpp
---

## 概要

一点代入と区間クエリが混ざった列を、オフラインで処理します。初期配列を渡し、`add_update(i, value)` で代入、`add_query(l, r)` で区間クエリを登録します。各クエリには、それより前に登録した更新だけが反映されます。ID は登録順（クエリだけ）に $0$ から振られます。

最初のクエリより前の更新は、コールバックを呼ばずにまとめて一度だけ反映します。最後のクエリより後の更新は無視します。クエリの間に更新が 1 つもなければ、更新を反映した配列に対する通常の Mo として処理します。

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

最初のクエリより前の更新、最後のクエリより後の更新、空区間を含む例です。

```cpp
#include <cassert>
#include <vector>
#include "Algorithm/MoWithUpdates.hpp"

int main() {
    std::vector<int> a{5, 6, 7};
    int sum = 0;
    MoWithUpdates mo(a,
                     [&](int, int x) { sum += x; },
                     [&](int, int x) { sum -= x; });
    mo.add_update(0, 1);    // 最初のクエリより前: a[0] = 1 として一度だけ反映される。
    mo.add_query(0, 3);     // ID 0: 1 + 6 + 7
    mo.add_query(1, 3);     // ID 1: 6 + 7
    mo.add_update(1, 0);    // a[1] = 0
    mo.add_query(0, 2);     // ID 2: 1 + 0
    mo.add_query(2, 2);     // ID 3: 空区間は 0
    mo.add_update(2, 100);  // 最後のクエリより後: 無視される。
    assert(mo.solve_all([&] { return sum; }) == (std::vector<int>{14, 13, 1, 0}));
    assert(sum == 0);
    assert(a[0] == 5);
}
```

## API 早見表

| 操作 | 内容 |
| --- | --- |
| `MoWithUpdates(initial, add, del)` | 初期配列 `std::vector<T>` を保持する。`add(i, value)`、`del(i, value)`。 |
| `add_query(l, r)` | $0\le l\le r\le N$ の $[l,r)$ を登録。ここまでの更新が反映される。 |
| `add_update(i, value)` | $0\le i<N$。`a[i]` に `value` を代入する。 |
| `reserve(q, u)` | クエリ数 $q$、更新数 $u$ の領域を確保。$u$ は省略可。 |
| `size()` / `empty()` | クエリの登録数 / クエリが空か。更新の数は含まない。 |
| `clear()` | 登録済みのクエリと更新を消す。初期配列とブロック幅の指定は残る。 |
| `set_block_size(b)` | ブロック幅 $b\ge0$。$0$（既定）で自動。全クエリが同時刻なら Mo のブロック幅になる。 |
| `solve(output)` | 各クエリの時点の配列と区間で `output(id)` を呼ぶ。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。 |

## 制約・計算量・注意点

- `add_update` は加算ではなく代入です。同じ添字への連続した代入も扱えます。
- 最初のクエリより前に同じ添字への更新が複数あれば、最後の値が初期値になります。このとき `add`・`del` は呼ばれません。最後のクエリより後の更新は、どのクエリにも影響しません。
- コールバックの `value` は、その添字の現在の値です。`const T&` で渡されます（`T = bool` では `bool`）。区間内の添字が更新されると、更新前の値で `del(i, old)`、更新後の値で `add(i, new)` の順に呼びます。時刻を戻すときも、戻す前の値で `del`、戻した後の値で `add` を呼びます。区間外なら呼びません。
- 追加と削除はどちらの端にも起こります。`del` は `add` を打ち消すもので、順序に依存しない集計にしてください。追加していない要素に `del` を呼ぶことはありません。
- 集計は空から始まり、`solve` の終了時にも空に戻ります。`solve` ごとに初期配列から再計算するので、続けて何度でも実行できます。
- クエリが $0$ 個なら、更新があっても `solve` は何もしません。
- 範囲は `assert` で検査します（`NDEBUG` では無効）。列長、クエリ数、更新数は `int` に収まる必要があります。
- `T = bool`（`std::vector<bool>`）も使えます。
- `solve_all` の戻り値の要素型は、`get()` の戻り値型から参照と最上位の `const`・`volatile` を除いた型（`std::decay_t<decltype(get())>`）です。既定構築と代入ができない型は一時的に `std::optional` を使います。

### ブロック幅と計算量

$N$ を列長、$Q$ をクエリ数、$U$ を更新数とします。$U'$ は最後のクエリと最初のクエリの時刻の差で、その間に登録された更新の数です（$U'\le U$）。

**全クエリが同時刻（$U'=0$）の場合。** 先頭の更新を反映した配列に対する [Mo](https://mkr33m.github.io/mkreem_library/Algorithm/Mo.hpp.html) に任せます。`set_block_size` の値はそのまま Mo に渡り、$0$ なら Mo が幅を選びます。計算量は Mo と同じです。

**それ以外（$U'\ge1$）の場合。** ブロック幅 $B$ で、クエリを $(\lfloor l/B\rfloor,\lfloor r/B\rfloor)$ のセルに分け、次の順に処理します。

1. セルを左端のブロックの昇順に並べ、左端のブロックが奇数なら右端のブロックを逆順にします。
2. 同じセルのクエリは、安定な整列で登録順（時刻の昇順）のままです。空でないセルを順に見て、1 つおきに逆順にします。
3. 4 つ並んだクエリの中央 2 つを入れ替えると、隣り合うクエリ間の重み付き距離 $2\lvert\Delta t\rvert+\lvert\Delta l\rvert+\lvert\Delta r\rvert$ の和が真に減るときだけ入れ替えます。$\Delta t,\Delta l,\Delta r$ は時刻、左端、右端の差です。先頭から 1 回だけ走査します。

重み 2 は、時刻を 1 つ動かすとコールバックが最大 2 回呼ばれるためです。

全クエリについて、左端 $l$ の最大と最小の差を $X$、右端 $r$ の最大と最小の差を $Y$、長さ $r-l$ の最大と最小の差を $Z$ とし、$\mathrm{span}=\max(X,Y)$、$\mathrm{thin}=\min(X,Y,Z)$ とします。入れ替える前の移動回数は次のとおりです。

| 移動 | 回数 |
| --- | --- |
| 左右の端 | $O\bigl(Q\min(B,N)+N(1+N/B)\bigr)$ |
| 時刻 | $O\bigl(U'(1+\mathrm{span}/B)(1+\mathrm{thin}/B)\bigr)$ |

時刻の式は、クエリが入っているセルの数が $O\bigl((1+\mathrm{span}/B)(1+\mathrm{thin}/B)\bigr)$ であることによります。セルの中では時刻が一方向にしか動かないので、セルの切り替えを含めて 1 セルあたり $O(U')$ です。セルの数は次のように数えます。

- thin が $X$ か $Y$ なら、両端の広がりを辺とする長方形がすべてのセルを覆います。
- thin が $Z$ なら、左端の各ブロックについて、右端は幅が高々 $B+\mathrm{thin}$ の範囲に収まります。

表の 2 式は手動で指定した $B$（$B>N$ を含む）でも成り立ちます。

上の 2 式は手順 3 の入れ替えより前の回数です。入れ替えは重み付き距離の和を増やさないだけなので、入れ替えたあとは、端の移動と時刻の移動のそれぞれが上の式以下とは限りません。保証されるのは、重み付き和（時刻の移動回数の 2 倍と端の移動回数の和）が、上の 2 式から決まる上界以下になることです。コールバックは、時刻の移動 1 回で高々 2 回、端の移動 1 回で 1 回なので、総数もこの上界で抑えられます。これに最初のクエリへの移動と最後の削除の $O(N+U')$ が加わります。

自動幅は、$Q>0$ のとき次の実数 $b$ を $[1,\max(1,N)]$ に収め、小数点以下を切り捨てた値です。ここで $\mathrm{area}=\mathrm{span}\cdot\min(\mathrm{span},2\,\mathrm{thin})$ です。

$$b=\max\left(\frac{N}{\sqrt Q},\ 2\sqrt{\frac{\mathrm{span}\,U'}{Q}},\ 1.85\sqrt[3]{\frac{\mathrm{area}\,U'}{Q}}\right)$$

第 1 項は通常の Mo の幅です。第 2・第 3 項は、更新が多いほど幅を広げて時刻の移動を抑える項です。$N,Q,U$ が同程度なら $B=O(N^{2/3})$ で、全体は従来どおり $O(N^{5/3})$ 回のコールバックです。$Q=0$ のときは `solve` が何もしないので、幅は使いません。

セルの整列は $O(Q)$ 時間・空間です。格子全体のセル数 $(\lfloor N/B\rfloor+1)^2$ が $4Q$ 以下なら計数ソート、それを超える場合は $Q<4096$ なら `std::stable_sort`、$Q\ge4096$ なら基数ソートを使うので、手動で小さな幅を指定しても空間は $O(Q)$ に収まります。`solve` のたびに初期配列 $N$ 個と、最後のクエリまでの更新列（高々 $U$ 個）の `T` をコピーします。最初のクエリまでの更新の反映は `T` の交換 $O(U)$ 回です。それ以降の更新 1 回の反映では `T` の交換を 1 回行い、区間内の添字なら `add` と `del` を合わせて高々 2 回呼びます。空間は $O(N+Q+U)$ です。
