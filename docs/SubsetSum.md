---
title: SubsetSum
documentation_of: //Algorithm/SubsetSum.hpp
---

## 概要

非負整数の列 `a` から、各要素を高々 1 回ずつ使って作れる和（0/1 部分和）を扱います。ビット並列の DP で求め、和を作る要素の元の添字も復元できます。何を求めたいかで関数を選んでください。

- 和 `target` をちょうど作れるかだけなら `subset_sum_exists`。
- `limit` 以下で作れる最大の和なら `subset_sum_max`。
- 和 `target` を作る方法を 1 つ、つまり選ぶ要素の元の添字なら `subset_sum_indices`。
- 0 以上 `limit` 以下のすべての和を一度に調べたい（目標が複数、作れる和の個数や列挙）なら `subset_sum`。返り値は [DynamicBitset](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicBitset.hpp.html) です。

`#include "Algorithm/SubsetSum.hpp"` で使えます（C++17 以上。DynamicBitset を使うので GCC または Clang）。引数 `a` は `const std::vector<T>&` で、変更されません。`T` は整数型です。添字は 0 始まりです。

## 使用例

`a = {3, 5, 7, 11}` で 20 以下の和として作れるのは 0、3、5、7、8、10、11、12、14、15、16、18、19 の 13 通りです。

```cpp
#include <cassert>
#include <vector>
#include "Algorithm/SubsetSum.hpp"

int main() {
    std::vector<int> a = {3, 5, 7, 11};

    // 0 以上 20 以下の和の一覧。dp.test(s) が真なら和 s を作れる
    auto dp = subset_sum(a, 20);
    assert(dp.size() == 21);
    assert(dp.test(0) && dp.test(10) && dp.test(19));
    assert(!dp.test(1) && !dp.test(20));
    assert(dp.count() == 13);

    // 目標の和を作れるか、上限以下で作れる最大の和
    assert(subset_sum_exists(a, 10));
    assert(!subset_sum_exists(a, 20));
    assert(subset_sum_max(a, 20) == 19);   // 3 + 5 + 11
    assert(subset_sum_max(a, 2) == 0);     // 何も選ばない

    // 添字の復元。10 = a[0] + a[2]
    auto idx = subset_sum_indices(a, 10);
    assert((idx == std::vector<int>{0, 2}));

    // 作れない目標と、目標 0 は、どちらも空の vector
    assert(subset_sum_indices(a, 20).empty());
    assert(subset_sum_indices(a, 0).empty());
    assert(subset_sum_exists(a, 0));       // 目標 0 は何も選ばずに作れる

    // 入力は変わらない
    assert((a == std::vector<int>{3, 5, 7, 11}));
}
```

### 添字で 2 組に分ける

全体の半分以下で最大の和 `best` を求め、その和を作る添字を `side` に記録します。ABC204 D と同じ分け方で、どの要素がどちらの側かまで求める書き方です。

```cpp
#include <iostream>
#include <numeric>
#include <vector>
#include "Algorithm/SubsetSum.hpp"

int main() {
    const std::vector<int> a = {3, 5, 7, 11};
    const int sum = std::accumulate(a.begin(), a.end(), 0);   // 26
    const int best = subset_sum_max(a, sum / 2);               // 13 以下で最大の 12
    std::vector<int> side(a.size());                           // 1: 選んだ側、0: 残りの側
    for (int i : subset_sum_indices(a, best)) side[i] = 1;     // 12 = a[1] + a[2]
    for (int s : side) std::cout << s << ' ';                  // 0 1 1 0
    std::cout << '\n' << best << ' ' << sum - best << '\n';    // 12 14
}
```

## 操作一覧

$T$ は `limit` または `target` です。どの関数も同じ入力の要件と例外を持ちます（「制約・注意点」を参照）。

| 関数 | 意味 | 返り値 | 作れない場合・特別な場合 |
| --- | --- | --- | --- |
| `subset_sum_exists(a, target)` | 和がちょうど `target` の部分集合があるか | `bool` | `target == 0` は `true` |
| `subset_sum_max(a, limit)` | `limit` 以下で作れる最大の和 | `int` | 何も選べなくても、空集合の `0` を返す |
| `subset_sum_indices(a, target)` | 和がちょうど `target` になる部分集合の添字を 1 つ。昇順 | `std::vector<int>` | 作れないときは空。`target == 0` も空（こちらは成功） |
| `subset_sum(a, limit)` | 0 以上 `limit` 以下の各和を作れるか | `DynamicBitset`（長さ `limit + 1`） | 返り値を `dp` とすると、`dp.test(s)` が和 `s` を作れるか。`dp.test(0)` は常に真 |

`subset_sum` で目標が複数あるときは、最大の目標で 1 回だけ求めて、各目標を `dp.test(t)` で調べます。目標ごとに関数を呼ぶ場合と違い、DP は 1 回で済みます。

## 制約・注意点

### 入力と例外

- `a` は `std::vector<T>` で、`T` は整数型です。それ以外は `static_assert` でコンパイルエラーになります。`subset_sum_max({3, 5}, 8)` のように波括弧を直接渡すと `T` が決まらないので、`std::vector<int>` に入れて渡します。
- 要素は 0 以上です。0 の要素は和に影響しないので無視します。`limit` より大きい要素も使えないので無視し、`long long` や `unsigned long long` で `int` に収まらない値が混ざっていてもかまいません。
- `limit`、`target` は `int` で、0 以上 `INT_MAX` 未満です。

| 入力 | 結果 |
| --- | --- |
| `limit`、`target` が負 | `std::invalid_argument` |
| 要素が負（符号付きの `T`）。`limit` より大きい要素も検査する | `std::invalid_argument` |
| `limit == INT_MAX`、または `a.size()` が `INT_MAX` より大きい | `std::length_error` |

### 返る添字

- `subset_sum_indices` が返す添字は 0 始まりの昇順で、その要素の和がちょうど `target` です。和を作る方法が複数あるとき、どれが返るかは決まっていません。0 の要素と `target` より大きい要素の添字は含まれません。
- 空の返り値は、「作れない」と「`target == 0`」の 2 通りです。作れたかどうかは `target == 0 || !ids.empty()` で判定できます。`subset_sum_exists` を別に呼ぶと DP を 2 回行うことになります。

### 計算量と空間

- 時間は最悪 $O(N\lceil (T+1)/64\rceil + T)$、追加空間は $O(T+1)$（返り値を除く）です。$N$ は `a.size()` で、`subset_sum_indices` の復元を含めて同じ上界です。目安として $N=10^3$、$T=10^6$ なら、$N\lceil (T+1)/64\rceil$ は約 $1.6\times10^7$ です。
- 使う値（1 以上 `limit` 以下の要素）の最大公約数 $g$ で割って $T/g$ に縮めてから DP を行います。短くなるのは内部の DP だけで、`subset_sum` の返り値は必ず `limit + 1` ビットです。結果は $g$ の倍数の位置にだけ立ちます。$T$ が $g$ の倍数でなければ、`subset_sum_exists` は `false`、`subset_sum_indices` は空をすぐに返します。たとえば値がすべて $10^9$ の倍数なら、$2\times10^9$ の単一目標を調べる `subset_sum_exists` などは短いビット列で済みます。
- `limit` が小さいときや、上限内で高々 2 個しか選べないときなど、DP を行わずに答えが決まる場合もあります。
- `subset_sum_indices` は、和ごとの親の表（親は値のグループの番号）を持ちます。値の範囲が狭いときは、値ごとの個数の表も持ちます。どちらも `int` で、長さは最大 $T+1$ 程度です。$T$ が大きいときはメモリに注意してください。

### 結果を変えない高速化

使う値の総和を $S$ とします。0 の要素と `limit` より大きい要素は、最初から数えません。

- **補集合**: 和 $s$ を作れることと、和 $S-s$ を作れることは同じです。
  - `subset_sum` は `limit` と $S/2$ の小さい方までだけ求め、ビット列の並びを逆順にして、対称な位置 $S-s$ を埋めます。各ビットの値（真偽）を反転するのではありません。
  - `subset_sum_exists` と `subset_sum_indices` は、目標が $S$ に近いとき、選ばない側の和 $S-T$ を目標にします。`subset_sum_indices` は選ばれなかった要素の添字を返し、昇順は保たれます。
  - `subset_sum_max` は、選ばない側の和が小さいほうが有利なときに、同じ考え方で選ばない側の和の最小を探して $S$ から引きます。
- **重複圧縮**: 同じ値を（値、個数）にまとめ、個数を $1,2,4,\dots$ の束に分けて、束ごとに 1 回のシフトで更新します。値の範囲が狭ければ個数の表で、広くて対象の個数が値域より少ない場合だけソートでまとめます。
- **シフトと初到達記録の一体化**: `subset_sum_indices` では、シフトして OR する 1 回の走査の中で、新しく立ったビットだけ親を記録します。
- **連続部分の省略**: 小さい値から順に、$0$ から隙間なく作れる範囲は最初から立てておきます。以降も、立ち得るビットがすべて立った連続する区間（重みがすべて偶数なら偶数の位置だけ、など）は更新の対象から外します。
- **個数による範囲の限定**: 選べる個数から和の範囲を絞れる場合があります。$k$ 個選んだ和は最小値の $k$ 倍以上、最大値の $k$ 倍以下なので、シフト元の範囲が重ならないときは、その範囲ごとに更新します。
- **早期終了**: 解が確定したときだけ打ち切ります。作れないという判断を、推測では行いません。

単一目標の `subset_sum_exists`、`subset_sum_max`、`subset_sum_indices` では、使える要素数が少なく値域が広い場合に、DP の代わりに半分全列挙も自動で選びます。要素を前半と後半に分け、それぞれの部分和を昇順に保ったままマージして作り、左の和を小さい側から、右の和を大きい側から進めて目標と照合します。列挙する大きさは DP の上限に比例する範囲内に限るので、既存の最悪計算量は増えません。選ぶ条件の閾値は実装の調整で変わりうるため、ここでは固定しません。`subset_sum` には使いません。

## 添字の復元の仕組み

`dp[s]` は「和 $s$ を作れるか」を表すビット列で、値 $x$ を 1 個足す更新は `dp |= dp << x` です。以下では、補集合を使う場合も含め、DP で求める目標を $T$ と書きます。

なお、以下の 6 ステップは、一般の DP で経路を求める場合の説明です。目標が最大の要素や総和に一致する場合や、大きい値からの貪欲で作れる場合、上限内で高々 2 個しか選べないときなどは、DP を行わずに答えを返せる場合があります（高々 2 個でも常に省略するわけではありません）。使える要素数が少なく値域が広いときの半分全列挙（「結果を変えない高速化」を参照）でも、DP は行いません。また、大きい側の値を仮に選び、残りを小さい側の DP で作れた時点で打ち切ることもあります。どの解が返るかは決まっていません。

1. ビット列は $T$ で頭打ちにした長さだけ持ちます。初めて作れる和は全部で $T$ 個以下です。
2. 同じ値 $x$ が $c$ 個あるとき（$c$ は個数と $\lfloor T/x\rfloor$ の小さい方）、$1,2,4,\dots$ と最後の余りの個数の束に分け、束ごとに $x$ の倍数だけシフトします。同じ値の束は連続して処理します。各束を使うか使わないかで、$x$ を 0 個から $c$ 個まで、どの個数でも足せます。
3. 和 $s$ を初めて作れたときのグループの番号を、`parent[s]` に記録します。
4. グループ $x$ の処理中に初めて作れた $s$ は、処理前に作れた和 $s_0$ に $x$ を $m$ 個（$1\le m\le c$）足したものです。$x$ は 0 個から $c$ 個まで足せるので、$s-x$ も処理後の集合に入ります。$s-x$ を初めて作れたのは同じグループかそれ以前で、$s-kx$ は $k=m$ で $s_0$ に戻ります。つまり、$s$ から $x$ を引き続けると、処理前に作れた和へ $c$ 回以内で戻れます。
5. そこで $s=T$ から $s\leftarrow s-x$（$x$ は `parent[s]` のグループの値）を、隙間なく作れる先頭の範囲に入るまで繰り返し、グループごとに使う個数を数えます。引くたびに親の番号は増えないので、同じグループは連続して現れ、個数は元の個数以下です。先頭の範囲に入ったあとは、大きい値から必要な個数を取れば残りを作れます。
6. 最後に `a` を先頭から走査し、各値について必要な個数だけ先に現れる要素を選んで、添字を昇順に返します。補集合を使った場合は、選ばれなかった要素の添字を返します。

## Verify

- AOJ [ALDS1_5_A](https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_5_A): 最大の目標まで `subset_sum` を 1 回求め、各目標を `dp[t]` で答える（`tests/verify/subset_sum/ALDS1_5_A.test.cpp`）
- AtCoder [ABC204 D](https://atcoder.jp/contests/abc204/tasks/abc204_d): 全体の半分以下で作れる最大の和を `subset_sum_max` で求める（`tests/verify/subset_sum/abc204_d.test.cpp`）
- AtCoder [ABC240 C](https://atcoder.jp/contests/abc240/tasks/abc240_c): 各ジャンプの 2 つの値の差を重みにして `subset_sum_exists` で判定し、`subset_sum_indices` の添字の重みを引いて目標に一致することを確かめる（`tests/verify/subset_sum/abc240_c.test.cpp`）
- 回帰テスト: `tests/subset_sum.cpp`。長さ 5 以下で値が 0 から 3 のすべての列と乱数列を、全部分集合の列挙と比べ、`subset_sum`、`subset_sum_exists`、`subset_sum_max`、`subset_sum_indices`（添字が昇順で、和が目標に一致するか）を検査します。上限が 62 から 65、127 から 129 などの語の境界、0 の要素、上限より大きい要素、`long long`、`unsigned long long`、`unsigned char`、同じ値が 100000 個、総和に近い目標、最大公約数が 1 でない値、$10^9$ の倍数の値と $2\times10^9$ の目標、例外も含みます。
