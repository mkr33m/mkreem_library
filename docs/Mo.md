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
| 区間の異なる値の個数 | `mo_range_distinct(a, queries)`（後述） |
| 区間の転倒数 | `mo_range_inversions(a, queries)`（後述） |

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

異なる値の個数と転倒数だけなら、コールバックなしの関数で答えられます。次の例は、同値と空区間を含みます。

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Algorithm/Mo.hpp"

int main() {
    std::vector<int> a{3, 1, 3, 2, 2, 1};
    // ID 0: [0,6)  ID 1: [2,2)（空）  ID 2: [3,5) = {2, 2}
    // ID 3: [1,4) = {1, 3, 2}  ID 4: [2,6) = {3, 2, 2, 1}
    std::vector<std::pair<int, int>> queries{ {0, 6}, {2, 2}, {3, 5}, {1, 4}, {2, 6} };

    // 異なる値の個数。戻り値は登録順の std::vector<int>。
    assert(mo_range_distinct(a, queries) == (std::vector<int>{3, 0, 1, 3, 3}));

    // 転倒数（i < j かつ a[j] < a[i] の組）。戻り値は登録順の std::vector<long long>。
    // 同値の組は数えないので、{2, 2} は 0。{3, 2, 2, 1} は左から 3 + 1 + 1 + 0 = 5。
    assert(mo_range_inversions(a, queries) == (std::vector<long long>{9, 0, 0, 1, 5}));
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
| `get_order()` | 処理順（クエリ ID の列）への参照。未構築なら内部で `build` する。再構築で変わるため、残すならコピーする。 |
| `get_move_count()` | 初期区間から全クエリを辿る端の移動回数（コスト重みなし）。未構築なら内部で `build` し、数える部分は $O(Q)$。 |
| `solve(output)` | `output(id)` を処理順に呼ぶ。4 要素ずつ展開。 |
| `solve_unrolled<K>(output)` | 展開数 $K$ を指定する。$K$ は 1、2、4、8 のいずれか。`solve` は $K=4$。 |
| `solve_batch(output)` | 区間単位のコールバック（下記）で動かす。 |
| `solve_all(get)` | 引数なしの `get()` を各クエリで呼び、ID 順の `std::vector` を返す。 |
| `reset()` | 最後の区間を削除左の要素単位呼び出しで空にする。 |
| `reset_batch()` | `solve_batch` 用。最後の区間が空でなければ、削除左の区間呼び出し 1 回で空にする。 |

### 要素単位と区間単位

`solve` と `solve_unrolled` は要素ごとに `f(i)` を呼びます。呼ぶ順序は次のとおりです。

- 追加左は `i` が降順、追加右は昇順。
- 削除左は昇順、削除右は降順。

`solve_batch` では 4 つのコールバックを `f(l, r)`（半開区間 $[l,r)$、$l<r$ のときだけ）で呼びます。区間の中を処理する向きはコールバックが決めます。左追加と右削除は $r-1$ から $l$ へ、右追加と左削除は $l$ から $r-1$ へ走査すると、要素単位の呼び出しと同じ向きになります。2 コールバック形式では追加と削除を `f(l, r)` の形で書き、左右に同じものを使います。`solve_batch` で動かしたら `reset_batch()`、それ以外なら `reset()` を使ってください。

## 制約・計算量・注意点

- 型の推論に C++17 が必要です。コールバックは move-only でも構いません。2 コールバック形式では、追加・削除ともに区間のどちらの端にも起こるため、順序に依存しない集計にしてください。4 コールバック形式では、現在の区間が $[l,r)$ のとき、追加左は $l-1$、追加右は $r$（半開区間の右端の添字）、削除左は $l$、削除右は $r-1$ が対象です。
- 移動は先に広げてから縮めます。区間外の添字を削除することはなく、空区間や離れた区間の間でも同じです。初期区間 $[0,0)$ から $l>0$ の区間へ進むときは、いったん $[0,r)$ まで広げてから左を削除します。先頭のクエリが遠いときは `set_start_from_first(true)` が有効です。
- `add_query` の範囲は `assert` で検査します（`NDEBUG` では無効）。
- `solve` 系は集計状態を片付けません。もう一度実行する前に `reset()` / `reset_batch()` を呼ぶか、自分で集計を空に戻してください。`solve_all` も同様です。`clear()` は状態に触れないので、`clear` の後でも `reset()` で最後の区間を片付けられます。
- `solve_all` の戻り値の要素型は `std::decay_t<decltype(get())>` です。既定構築とムーブ代入の一方でもできない型は、いったん `std::optional` に入れてから移します（この場合もムーブ構築は必要です）。
- 幅 $0$ は自動選択で、$B=\max(1,\lfloor N/\sqrt Q\rfloor)$ を基準にします。`Hilbert` と `Morton` は幅を使いません。
- 同じ区間のクエリは連続して処理されます。

### 順序の選び方

`Auto` は次の順に決めるヒューリスティックで、最適性の保証はありません。コスト設定を使い、始点も考慮します。

1. 幅が自動（$0$）で、左端と右端が登録順にそれぞれ単調（非減少または非増加。左右で向きが違ってもよい）なら、標本探索も局所探索も行わず、登録順か逆順をそのまま使います。どちらかは、コスト設定と始点から見て移動コストが小さいほうで、等しければ登録順です。このとき `get_order()` は $0,1,\ldots,Q-1$ かその逆順です。
2. 1 を使わない場合（単調でない、または幅を手動で指定した場合。幅を指定したときは、単調でもここへ進みます）は、クエリから小さな標本を取り、幅・左右の反転・曲線順（`Snake`、`Hilbert`、`Morton`）を比較して選び、並べた後に局所探索で改善します。幅を自動にしたときだけ、標本が偏って移動回数が $4N\sqrt Q+Q$ を超える場合に `Snake` へ切り替えます。幅を指定すると `Hilbert` と `Morton` は候補にしません。$Q\le64$ または $N=0$ のときは標本探索をせず、`Snake`（幅は指定値、自動なら $\max(1,\lfloor N/\sqrt Q\rfloor)$）で並べて局所探索だけを行います。
3. 幅が自動で $Q\ge128$ のとき、2 で並べた直後（`Snake` への切り替え判定と局所探索より前）に、隣り合う同一区間の組を数えます。その数が $\lfloor Q/2\rfloor$ 以上なら、重複を除いた異なる区間だけで 1、2 の手順をやり直して順序を決めます（局所探索はそのやり直しの中で行われます）。同じ区間のクエリは、まとまったまま並びます。

幅を指定した `Auto` は 1 と 3 を行いません。

明示した `Snake`、`Hilbert`、`Morton` は、従来どおり標本や局所探索を行わず、その順で並べ替えるだけです。1 の単調な場合の登録順・逆順や、3 の再計画もしません。前処理は軽い反面、`Auto` より移動回数が増えることがあります。移動回数は `get_move_count()` で確認できます。

計測区間にも注意してください。`build()` の結果は、設定やクエリを変えるまで保持されます。先に `build()` を呼んでから `solve` だけを測ると、キャッシュ済みの前処理は含まれません。前処理を含めて比べるときは、`build()` も計測区間に入れてください。

コールバックの重さが追加と削除、左右で違うときは `set_move_cost` を設定します。コストに応じた幅と軸（左右の反転）の探索を行うのは `Auto` だけで、局所探索にも使われます。明示した `Snake` の自動幅は、コストによらず $\max(1,\lfloor N/\sqrt Q\rfloor)$ で固定です。`Hilbert` と `Morton` の並びにも影響しません。

### 計算量

$Q$ をクエリ数、$M$ を端の移動回数とします。$C$ は `add`/`del` の要素単位の呼び出し 1 回、$C_{\mathrm{out}}$ は `output(id)` 1 回の計算量です。

- 並べ替えは、$Q<4096$ の小さいときは比較ソートで $O(Q\log (Q+1))$、$Q\ge4096$ では固定長の基数ソートで $O(Q)$ です。`Auto` では標本の比較と局所探索の $O(Q)$ が加わります（単調な場合は並べ替えず $O(Q)$、重複による再計画も同じ見積もり）。空間は $O(Q)$ です。
- 明示した `Snake` で幅 $B$ を指定したとき、$M=O(QB+N^2/B)$ です。幅が自動の `Snake` は $B=\max(1,\lfloor N/\sqrt Q\rfloor)$ で $M=O(N\sqrt Q+Q)$ です。幅が自動の `Auto` も、上記の切り替えにより同じ $O(N\sqrt Q+Q)$ です。単調な場合の登録順・逆順は端の移動が高々 $4N$ 回、重複の再計画は異なる区間数に対して同じ上界で、どちらもこの上界を超えません。ただし `Auto` の局所探索は、$al+dl\ne ar+dr$ のコスト設定では重み付きの距離で改善するため、その設定での上界はこのページでは述べません。
- 集計部分の時間は $O(M\,C+Q\,C_{\mathrm{out}})$ です。$M$ が上の自動幅の上界なら $O((N\sqrt Q+Q)\,C+Q\,C_{\mathrm{out}})$ になります。`solve_batch` では、区間 1 回の呼び出しが長さに比例する時間で済むものとして同じ見積もりです。前処理を含めた全体は、これに並べ替えの時間が加わります。
- `solve_all` の `output` は、`get()` の呼び出しと結果の格納です。そのため $C_{\mathrm{out}}$ には `get()` 1 回と要素のムーブ（`std::optional` 経由なら構築と最後の移動）が入り、結果の領域は $O(Q)$ です。
- 幅を指定した `Auto`、`Hilbert`、`Morton` の移動回数は、このページでは保証を述べません。
- $Q=0$ なら `solve` は何もしません。

## 異なる値の個数と転倒数

区間の異なる値の個数、または転倒数を答えるだけなら、コールバックを書かずに次の 2 つの関数が使えます。どちらも `Algorithm/Mo.hpp` にあり、クエリを `std::vector<std::pair<int, int>>` で受け取ります。

| 関数 | 求めるもの | 戻り値 |
| --- | --- | --- |
| `mo_range_distinct(a, queries)` | $[l,r)$ の異なる値の個数 | `std::vector<int>` |
| `mo_range_inversions(a, queries)` | $[l,r)$ の転倒数。$l\le i<j<r$ かつ `a[j] < a[i]` の組の数 | `std::vector<long long>` |

- `a` は `std::vector<T>` です。`T` は `<` が狭義弱順序になる型で、`int`、`long long`、`bool`、`unsigned`、`std::string` などが使えます。どちらにも `<` が成り立たない 2 つの値は同じ値とみなし、`==` は使いません。
- `queries[i]` は $(l,r)$ で、0-indexed の半開区間 $[l,r)$、$0\le l\le r\le N$ です。範囲は `assert` で検査します（`NDEBUG` では無効）。$N=$ `a.size()` と $Q=$ `queries.size()` は `int` の範囲に収めてください。
- 戻り値は `queries` の登録順で、$i$ 番目が `queries[i]` の答えです。空区間（$l=r$）の答えは $0$、`queries` が空なら空の `std::vector` です。同じ区間の重複も構いません。
- 転倒は `a[j] < a[i]` が真の組だけを数えるので、同値の組は含みません。`a` がすでに `<` で非減少なら、答えはすべて $0$ です。
- 内部で `Mo` を使うときは既定の設定（`Auto`、自動幅）で動き、順序や幅は変えられません。`mo_range_inversions` は常に使い、`mo_range_distinct` は未確定のクエリが 1～255 件のときだけ使います。

使い分けは、求めたいものでそのまま決まります。異なる値の個数なら `mo_range_distinct`、転倒数なら `mo_range_inversions` です。ほかの集計や、`<` で比べられない値には、`Mo` 本体にコールバックを書いてください。

### 仕組み

`mo_range_distinct` は、`a` を値で安定に整列して、各位置 `i` について同じ値の直前の位置 `prev[i]`（なければ $-1$）と直後の位置 `next[i]`（なければ $N$）を求めます。

まず、次の区間は `Mo` や走査に回さず即答します。

- 長さが `gap` 以下: 全要素が異なるので $r-l$ です。`gap` は、同じ値が再び現れるまでの位置の差の最小値（最短再出現間隔）で、再出現がなければ $N$ です。
- 長さが `absent` より長い: すべての種類を含むので、`a` 全体の異なる値の個数です。`absent` は、各値について「その値を含まない最長の連続区間（配列の先頭側と末尾側を含む）」の長さを求め、その最大（最長不在長）を取ったものです。

どちらでもない区間が未確定で、その件数を $K$ とします。$K=0$ ならここで終了です。残りは $K$ に応じて次のどちらかで答えます。

- $1\le K\le255$: 未確定の区間だけを `Mo` に渡し、`solve_batch` で動かします。現在の区間が $[L,R)$ のとき、位置 `i` を左端から足す・引くときは `next[i] >= R`、右端から足す・引くときは `prev[i] < L` が成り立つ場合だけ、異なる値が 1 増減します。この条件を連続した添字の比較として数えるので、値ごとの頻度表は引きません。
- $K\ge256$: 右端ごとにクエリをまとめ、右端 $r$ を $1$ から $N$ へ一方向に走査します。`next[x] < r` となる位置 `x`（同じ値が $[x,r)$ にもう一度現れる位置）を 1 ビットで立て、64 要素ごとの個数を `FenwickTree<int>` で管理します。クエリ $[l,r)$ は、立っているビットのうち $l$ 以上の個数（全体の個数から $l$ 未満の個数を引いたもの）が区間内の重複位置の数です。答えは区間長 $r-l$ からこれを引いた値になります。$l$ 未満の個数は、Fenwick tree の 64 要素ごとの接頭辞和と、端のワードの `popcount` で求めます。

`mo_range_inversions` は二次オフラインの Mo です。まず、同値を出現順に並べて順位 $\mathrm{rank}_i$ を付けます。$i<j$ のとき、`a[j] < a[i]` と $\mathrm{rank}_i>\mathrm{rank}_j$ は同値なので、順位が互いに異なる列の転倒数に帰着します。

$G(t)$ を先頭 $[0,t)$ の転倒数、$C(l,r)$ を $i<l$、$j<r$、$\mathrm{rank}_i>\mathrm{rank}_j$ を満たす組 $(i,j)$ の数とすると、答えは次の式です（`Algorithm/Mo.hpp` のコメントも参照）。

$$\mathrm{ans}(l,r)=G(r)+\frac{l(l-1)}{2}-G(l)-C(l,r)$$

$i,j<l$ で $\mathrm{rank}_i>\mathrm{rank}_j$ となる組は、順位が互いに異なるので、$l$ 個から 2 個を選ぶ $l(l-1)/2$ 組です。したがって $C(l,r)-l(l-1)/2$ は、$i<l\le j<r$ で順位が逆転する組の数に等しく、$G(r)$ から $G(l)$ とこの数を引いた残りが $[l,r)$ の転倒数です。

$G$ は配列を左から 1 回走査して求めます。$C$ は、Mo で端を動かすたびに次のように変わります。$\mathrm{lt}(t,x)$ を「$[0,t)$ のうち順位が $x$ 未満の要素の数」とします。

- 左端を右へ動かす（$l$ が増える）と、通り過ぎた各 $i$ について $\mathrm{lt}(r,\mathrm{rank}_i)$ だけ $C$ が増えます。左へ動かすと同じ量だけ減ります。
- 右端を右へ動かす（$r$ が増える）と、新しく入った各 $j$ について $l-\mathrm{lt}(l,\mathrm{rank}_j)$ だけ $C$ が増えます。左へ動かすと同じ量だけ減ります。$[0,l)$ には $j$ 自身が含まれず、順位は互いに異なるので、順位が $\mathrm{rank}_j$ より大きい要素は $l-\mathrm{lt}(l,\mathrm{rank}_j)$ 個です。

右端のほうは未満の個数に負号が付く点に注意してください。実装は答えの式に合わせて $-C$ の変化を記録します。そのため符号は逆で、左端を左へ動かすと $+\mathrm{lt}(r,\mathrm{rank}_i)$、右へ動かすと $-\mathrm{lt}(r,\mathrm{rank}_i)$ です。右端を右へ動かすと $-l+\mathrm{lt}(l,\mathrm{rank}_j)$、左へ動かすと $+l-\mathrm{lt}(l,\mathrm{rank}_j)$ です。定数 $l$ の項は移動のその場で足し、$\mathrm{lt}$ の合計は、移動のたびには処理せず $t$ ごとに記録しておいて、配列を左から走査しながら順位の個数表でまとめて答えます。$t$ は、左端の移動では動かす時点の $r$、右端の移動では $l$ です。個数表は順位を約 $\sqrt N$ 個ずつのブロックに分けた 2 段で、要素の追加が $O(\sqrt N)$、照会が $O(1)$ です。

### 関数の計算量

値の整列、Mo の前処理、本体に分けて示します。$K$ は `mo_range_distinct` で即答できなかったクエリ数です。

- 値の整列（同値を出現順に並べる）: `T` が 32 ビット以下の整数型なら、$N<4096$ は比較ソートで $O(N\log(N+1))$、$N\ge4096$ は基数ソートで $O(N)$ です。すでに非減少なら線形の検査で済みます。それ以外の型は `std::stable_sort` で、`<` の比較は通常 $O(N\log(N+1))$ 回です。
- Mo の前処理: 前節「計算量」の並べ替えと同じです。Mo に渡すクエリ数を $Q_{m}$ とすると、$Q_{m}<4096$ なら $O(Q_{m}\log(Q_{m}+1))$、$Q_{m}\ge4096$ なら $O(Q_{m})$ で、`Auto` の標本比較と局所探索の $O(Q_{m})$ が加わります。`mo_range_inversions` では $Q_{m}=Q$ です。`mo_range_distinct` で `Mo` を使うのは $1\le K\le255$ のときだけで、$Q_{m}=K$、比較ソートの $O(K\log(K+1))$ です（$K=0$ と $K\ge256$ では `Mo` を使いません）。
- 本体:
  - `mo_range_inversions` は $O(N\sqrt N+N\sqrt Q+Q)$ です。端の移動の合計が $O(N\sqrt Q+Q)$ で、これに順位の個数表の更新 $O(N\sqrt N)$ が加わります。
  - `mo_range_distinct` は、値の整列と上記の前処理に加えて、前後の同値位置の計算、即答の判定、クエリの振り分けの $O(N+Q)$ がかかります。さらに $1\le K\le255$ の小 $K$ では移動に $O(N\sqrt K+K)$、$K\ge256$ の大 $K$ では右端ごとの走査に $O((N+K)\log(2+N/64))$ です。
- 空間: どちらも $O(N+Q)$ です。

## Verify

- [Library Checker Static Range Count Distinct](https://judge.yosupo.jp/problem/static_range_count_distinct): `mo_range_distinct` で答えます（`tests/verify/mo/static_range_count_distinct.test.cpp`）。
- [Library Checker Static Range Inversions Query](https://judge.yosupo.jp/problem/static_range_inversions_query): `mo_range_inversions` で答えます（`tests/verify/mo/static_range_inversions_query.test.cpp`）。
- [AtCoder ABC293 G](https://atcoder.jp/contests/abc293/tasks/abc293_g): 2 コールバックの `Mo` で値ごとの個数を更新し、区間内で値が等しい 3 つ組の数を求めます（`tests/verify/mo/abc293_g.test.cpp`）。

`tests/mo.cpp` は、`mo_range_distinct` と `mo_range_inversions` を愚直な計算と比べます。空の配列、`long long`・`bool`・`unsigned`・`std::string`、$N\le40$ のすべての区間、降順に並んだ $N=10^5$ の配列で確認しています。さらに、長さ 192 の配列に、長さだけでは決まらない区間を 255、256、4096 件与え、$K$ の境界と 64 要素の境界をまたぐ場合も確認しています。
