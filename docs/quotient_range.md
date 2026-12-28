---
title: quotient_range
documentation_of: //Math/quotient_range.hpp
---

## 概要

$\lfloor n/i \rfloor$ や $\lceil n/i \rceil$ が等しくなる添字 $i$ の連続区間（以下「ブロック」）は $O(\sqrt n)$ 個です。このライブラリは、ブロックの列挙、商の添字付けと商を添字とする配列、床関数の総和と個数の公式を提供します。C++17 以上と、`__int128_t` が使える GCC / Clang を想定しています。

**区間の端の扱いが 2 通りあります。** 従来の `quotient_range(n)` と出力再利用版 `quotient_range(n, out)` は閉区間 `[l, r]`、それ以外の API はすべて半開区間 `[l, r)` です。旧 API の `[l, r]` は新 API の `[l, r + 1)` に当たります。

### 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| $\lfloor n/i \rfloor$ が等しいブロックを順に処理する | `floor_ranges` |
| $\lceil n/i \rceil$ が等しいブロックを順に処理する | `ceil_ranges` |
| 商の昇順（添字の降順）に処理する | 列挙の結果に `.reversed()` |
| 複数の商が同時に一定のブロック（床と切り上げの混在可） | `joint_quotient_ranges` |
| 区間 $[a, b]$ にある $i$ の倍数の個数が一定のブロック | `multiple_count_ranges` |
| 多数の $x$ について、各 $i$ ごとの $\lfloor x/i \rfloor$ の合計 | `quotient_events` |
| $k$ 番目の商、商の添字、商ごとの区間・個数 | `QuotientTable` |
| 商ごとに値を持つ配列（DP など） | `QuotientArray` |
| $\sum \lfloor n/i \rfloor$ など 5 種類の総和 | `sum_quotients` ほか |
| 条件を満たす組の個数（3 種類） | `count_product_leq` ほか |
| ブロックの重みと商の関数による一般の総和 | `quotient_sum` |
| $ij \le n$ を満たす組についての $f(i)g(j)$ の総和 | `hyperbola_sum` |
| 閉区間・tuple 形式で受け取る（従来の API） | `quotient_range` |

## 使用例

最初のコード以外は include を省略します。コメントは $n = 10$ など小さい入力での結果です。

### ブロックの列挙（床・切り上げ・逆順）

```cpp
#include "Math/quotient_range.hpp"

long long sum = 0;
for (auto [q, l, r] : floor_ranges(10)) {   // 添字 i = 1..10、半開区間 [l, r)
    // {q, l, r} は {10, 1, 2} {5, 2, 3} {3, 3, 4} {2, 4, 6} {1, 6, 11} の順
    sum += q * (r - l);
}
// sum == 27（floor(10/i) の i = 1..10 の和）

for (auto [q, l, r] : ceil_ranges(10)) {
    // ceil(10/i): {10, 1, 2} {5, 2, 3} {4, 3, 4} {3, 4, 5} {2, 5, 10} {1, 10, 11}
}
for (auto [q, l, r] : floor_ranges(10).reversed()) {
    // 商の昇順: {1, 6, 11} {2, 4, 6} {3, 3, 4} {5, 2, 3} {10, 1, 2}
}
for (auto [q, l, r] : floor_ranges(10, 3, 8)) {
    // 添字を [3, 8) に限る。ここでは右端だけが切られる（[6, 11) が [6, 8) になる）: {3, 3, 4} {2, 4, 6} {1, 6, 8}
}

// ブロック内の添字の和は sum_i()。ABC172 D は、積が n 以下の正整数の組 (a, b) すべてについて a*b を足す問題
long long n = 10;
__int128_t ans = 0;
for (auto b : floor_ranges(n)) ans += b.sum_i() * b.q * (b.q + 1) / 2;   // ans == 170
```

### 同時列挙と倍数の個数

```cpp
// floor(10/i) と ceil(7/i) がともに一定のブロック。行は {商, 商, l, r}
for (auto [x, y, l, r] : joint_quotient_ranges(10, ceil_term(7), 1, 11)) {
    // {10, 7, 1, 2} {5, 4, 2, 3} {3, 3, 3, 4} {2, 2, 4, 6} {1, 2, 6, 7} {1, 1, 7, 11}
}

// 3 個以上は std::array で渡す（個数はコンパイル時に決まる）。床と切り上げの混在は QuotientTerm の配列で表す。
// 行は std::array<long long, 5> で {商 0, 商 1, 商 2, l, r}
for (const auto& row : joint_quotient_ranges(std::array{floor_term(10), ceil_term(7), floor_term(5)}, 1, 11)) {
    // row[0], row[1], row[2] が商、[row[3], row[4]) が添字の範囲
}

// 区間 [4, 10] に含まれる i の倍数の個数が一定のブロック。行は {個数, l, r}
for (auto [cnt, l, r] : multiple_count_ranges(4, 10)) {
    // {7, 1, 2} {4, 2, 3} {2, 3, 4} {2, 4, 6} {1, 6, 11}   ← 個数 2 のブロックが隣り合う
}

// JSC2021 C: [a, b] が i の倍数を 2 個以上含むような最大の i（問題では a, b は入力）
long long a = 101, b = 139;
long long best = 0;
for (auto [qa, qb, l, r] : joint_quotient_ranges(a - 1, b, 1, b - a + 1)) {
    if (qb - qa >= 2) best = r - 1;   // 条件を満たす最後のブロックの r - 1 が最大の i
}
// best == 34（[101, 139] に 34 の倍数 102 と 136 がある）
```

### イベント

```cpp
std::vector<long long> a = {10, 7};
auto ev = quotient_events(a, 1, 11);   // 添字 [1, 11)
// ev は (位置, 差分) の列: (1, 17) (2, -9) (3, -3) (4, -2) (6, -1) (8, -1) (11, -1)

__int128_t cur = 0;
std::size_t k = 0;
for (long long i = 1; i < 11; ++i) {
    for (; k < ev.size() && ev[k].first == i; ++k) cur += ev[k].second;
    // cur == floor(10/i) + floor(7/i)。i = 1..10 で 17, 8, 5, 3, 3, 2, 2, 1, 1, 1
}
```

### 商の直接アクセス

```cpp
QuotientTable qt(10);     // 商は昇順に 1, 2, 3, 5, 10
qt.cache();               // 任意。構築 O(√n)、参照 O(1)。[]・width は全域、interval(q)・freq(q) は q <= floor(sqrt(n)) で除算が表引きになる（大きい q は除算が残る）
qt.size();                // 5
qt[3];                    // 5      商の昇順 3 番目（0-indexed）
qt.index(5);              // 3      商 -> 添字。商でなければ -1（qt.index(4) == -1）
qt.lower_bound(4);        // 3      4 以上の最初の商 qt[3] == 5 の添字
qt.interval(2);           // (4, 6) floor(10/i) == 2 となる i は [4, 6)
qt.freq(2);               // 2      その個数
qt.width(3);              // 2      左端の昇順（商の降順）で 3 番目のブロックの幅。商は qt[qt.size() - 1 - 3] == 2

QuotientArray<long long> dp(10, 0);   // 添字は商そのもの。有効なのは 1, 2, 3, 5, 10
dp[10] = 1;
dp[5] += dp[10];
dp.by_index(0) = 7;                   // 商の昇順 0 番目（dp[1] と同じ）。dp[4] は std::out_of_range
```

### 総和・個数・重み付き・双曲線

```cpp
sum_quotients(10);              // 27   Σ floor(10/i)
sum_ceil_quotients(10);         // 33   Σ ceil(10/i)
sum_weighted_quotients(10);     // 87   Σ i * floor(10/i)
sum_remainders(10);             // 13   Σ (10 mod i)
sum_squared_quotients(10);      // 147  Σ floor(10/i)^2
sum_quotients(10, 4, 8);        // 6    i = 4..7 だけ
sum_quotients<long long>(10);   // 戻り値の型 T を指定（既定は __int128_t）

count_product_leq(3, 4, 6);         // 9   1<=i<=3, 1<=j<=4, ij<=6 の組の個数
count_product_range(3, 4, 4, 7);    // 4   そのうち 4 <= ij < 7
count_equal_quotients(10, 12);      // 5   floor(10/i) == floor(12/i) となる i（1 <= i <= 12）

// quotient_sum: ブロックごとに range_weight(l, r) * func(q) を足す
auto weight = [](long long l, long long r) { return (__int128_t(l) + r - 1) * (r - l) / 2; };   // [l, r) の i の和。積が long long を超え得るので __int128_t で計算する
auto value = [](long long q) { return q; };
quotient_sum(10, weight, value);          // 87   Σ i * floor(10/i)
quotient_sum(10, 4, 8, weight, value);    // 31   i = 4..7 だけ

// hyperbola_sum: Σ_{ij<=n} f(i) g(j)。prefix は 1 から x までの和
auto id = [](long long i) { return i; };
auto tri = [](long long x) { return __int128_t(x) * (__int128_t(x) + 1) / 2; };
hyperbola_sum(10, id, id, tri, tri);      // 170  Σ_{ij<=10} i*j
```

### 従来の閉区間 API

```cpp
long long sum = 0;
for (auto [q, l, r] : quotient_range(10LL)) {   // 閉区間 [l, r]
    sum += q * (r - l + 1);                      // 最後の要素は {1, 6, 10}
}
// sum == 27

std::vector<std::tuple<long long, long long, long long>> buf;
quotient_range(10LL, buf);                       // buf の容量を再利用して書き込む
```

## 早見表

### 列挙（半開区間 `[l, r)`）

| 名前 | 内容 |
| --- | --- |
| `floor_ranges(n)` | $1 \le i \le n$ について $\lfloor n/i \rfloor$ が一定のブロックを、`i` の昇順（商の降順）に列挙する。要素は `QuotientBlock` |
| `floor_ranges(n, l, r)` | 添字を `[l, r)` に限る（`1 <= l <= r`）。両端のブロックはここで切られる |
| `ceil_ranges(n)`, `ceil_ranges(n, l, r)` | $\lceil n/i \rceil$ 版 |
| `.reversed()` | 逆順（`l` の降順、商の昇順）の列挙を返す。もう一度呼ぶと元の順 |
| `b.q`, `b.l`, `b.r` | ブロック `b` の商と、添字の範囲 `[l, r)` |
| `b.size()` | `r - l` |
| `b.sum_i()` | $\sum i$（`__int128_t`） |
| `b.sum_i2()` | $\sum i^2$（`__int128_t`）。収まらなければ `std::overflow_error` |
| `b.sum_mod(n)` | $\sum (n \bmod i)$（`__int128_t`、$n \ge 0$） |
| `floor_term(n)`, `ceil_term(n)` | 同時列挙に渡す商の指定（`QuotientTerm`） |

### 同時列挙・倍数・イベント

| 名前 | 内容 |
| --- | --- |
| `joint_quotient_ranges(arr, l, r)`, `joint_quotient_ranges(arr)` | `std::array<T, K>`（$K \ge 1$）の $K$ 個の商が同時に一定のブロック。行は `std::array<long long, K + 2>` で `{商 0, ..., 商 K-1, l, r}`。`T` は整数（床）か `QuotientTerm` で、配列の要素はすべて同じ型。引数を省くと `[1, 最大の n + 1)` |
| `joint_quotient_ranges(a, b, l, r)`, `joint_quotient_ranges(a, b)` | $K = 2$ の版。`a` と `b` は別の型でもよい（`joint_quotient_ranges(a, ceil_term(b))`） |
| `multiple_count_ranges(a, b, l, r)`, `multiple_count_ranges(a, b)` | 区間 $[a, b]$ にある `i` の倍数の個数 $\lfloor b/i \rfloor - \lfloor (a-1)/i \rfloor$ が一定のブロック。行は `{個数, l, r}`。$1 \le a \le b$。両方の商が同時に変わるため、同じ個数のブロックが隣り合うことがある |
| `for_each_quotient_event(values, l, r, emit)` | `values` の各 `x` について、$\lfloor x/i \rfloor$ が変わるブロックの先頭 `i` で `emit(i, 差分)` を呼ぶ。最後の商が 0 でなければ、終端 `r` で `emit(r, -最後の商)` も呼ぶ |
| `quotient_events(values, l, r)`, `quotient_events(values)` | 上のイベントを位置の昇順にまとめた `std::vector<std::pair<long long, __int128_t>>`。同じ位置は合算し、差分 0 は除く。位置 `i` までの差分の累積が各 `x` の $\lfloor x/i \rfloor$ の合計になる。引数を省くと `[1, 最大値 + 1)` |

### 商へのアクセス

`QuotientTable qt(n)`（$n \ge 0$）:

| 名前 | 内容 |
| --- | --- |
| `qt.size()` | 異なる商の個数（`quotient_count(n)` と同じ） |
| `qt.cache()` | 構築 $O(\sqrt n)$、参照 $O(1)$ の表を作る。`[]` と `width` は全域で、`interval(q)` と `freq(q)` は $q \le \lfloor\sqrt n\rfloor$ のとき、除算の代わりに表引きになる（大きい `q` は除算が残る）。何度呼んでもよい |
| `qt[k]` | 商の昇順で `k` 番目（0-indexed）。範囲外は `std::out_of_range` |
| `qt.index(q)` | 商 `q` の添字。商でなければ `-1` |
| `qt.contains(q)` | `q` が商か |
| `qt.lower_bound(x)`, `qt.upper_bound(x)` | `x` 以上、`x` より大きい最初の商の添字（なければ `size()`） |
| `qt.interval(q)` | $\lfloor n/i \rfloor = q$ となる `i` の半開区間を `std::pair` で返す。商でなければ `(1, 1)` |
| `qt.freq(q)` | その `i` の個数。商でなければ 0 |
| `qt.width(k)` | 区間を左端の昇順（商の降順）に並べたときの `k` 番目の幅。対応する商は `qt[qt.size() - 1 - k]`。範囲外は `std::out_of_range` |

関数:

| 名前 | 内容 |
| --- | --- |
| `quotient_count(n)` | 異なる商の個数 |
| `contains_quotient(n, q)` | `q` が商か |
| `quotient_values(n)` | 商の昇順の `std::vector<long long>` |
| `kth_quotient(n, k)`, `quotient_index(n, q)`, `quotient_interval(n, q)` | `qt[k]`, `qt.index(q)`, `qt.interval(q)` を 1 回だけ呼ぶ版（毎回 `QuotientTable` を作る） |

`QuotientArray<T> a(n)` または `a(n, init)`:

| 名前 | 内容 |
| --- | --- |
| `a[q]`, `a.at(q)` | 商 `q` に対応する要素。商でなければ `std::out_of_range` |
| `a.by_index(k)` | 商の昇順で `k` 番目の要素。範囲外は `std::out_of_range` |
| `a.size()`, `a.fill(v)` | 要素数、全要素を `v` にする |
| `a.table()` | `QuotientTable` への const 参照 |

### 総和・個数・重み付き・双曲線

5 つの総和は、`(n)` が $1 \le i \le n$、`(n, l, r)` が `i` を `[l, r)`（`1 <= l <= r`）に限った和です。どちらも `template <class T = __int128_t>` で、整数として正確に求めた値を最後に `T` へ変換します。`T` に `ModInt998244353` や `ModInt` などの自前の modint（`Math/ModInt.hpp`）を指定してもよく、法が合成数でも使えます。

| 名前 | 値 |
| --- | --- |
| `sum_quotients` | $\sum \lfloor n/i \rfloor$ |
| `sum_ceil_quotients` | $\sum \lceil n/i \rceil$ |
| `sum_weighted_quotients` | $\sum i \lfloor n/i \rfloor$ |
| `sum_remainders` | $\sum (n \bmod i)$ |
| `sum_squared_quotients` | $\sum \lfloor n/i \rfloor^2$ |

3 つの個数（$a, b \ge 0$、戻り値は `__int128_t`）:

| 名前 | 値 |
| --- | --- |
| `count_product_leq(a, b, x)` | $1 \le i \le a$, $1 \le j \le b$, $ij \le x$ を満たす組 $(i, j)$ の個数。$x \le 0$ なら 0 |
| `count_product_range(a, b, l, r)` | 上で $l \le ij \lt r$ を満たす組の個数。$l \le r$（$l \le 0$ も可） |
| `count_equal_quotients(a, b)` | $1 \le i \le \max(a, b)$ で $\lfloor a/i \rfloor = \lfloor b/i \rfloor$ となる $i$ の個数 |

重み付きの総和と双曲線法:

| 名前 | 内容 |
| --- | --- |
| `quotient_sum(n, l, r, range_weight, func)`, `quotient_sum(n, range_weight, func)` | `i` を `[l, r)`（省略時は `[1, n + 1)`）に限り、ブロックごとに `range_weight(l, r) * func(q)` を足す。`range_weight(l, r)` は `[l, r)` の重みの総和、`func(q)` は商の関数。整数の戻り値は乗算前に `__int128_t` へ拡張される。`modint` なども使える |
| `hyperbola_sum(n, f, g, prefix_f, prefix_g)` | $ij \le n$ を満たす組での $f(i)g(j)$ の総和。`prefix_f(x)`, `prefix_g(x)` は $i = 1, \ldots, x$ の和。`f`, `g` は $i \le \lfloor\sqrt n\rfloor$ で、`prefix_f`, `prefix_g` は $\lfloor\sqrt n\rfloor$ 以上 $n$ 以下の引数で呼ばれる。型の扱いは `quotient_sum` と同じ |

### 従来の API（閉区間 `[l, r]`）

| 名前 | 内容 |
| --- | --- |
| `quotient_range(n)` | `std::vector<std::tuple<T, T, T>>` で `(商, 左端, 右端)` を左端の昇順（商の降順）に返す。`T` は整数型（`__int128_t` も可）。$n \le 0$ なら空 |
| `quotient_range(n, out)` | 同じ内容を `out` に書き込み、容量を再利用する。要素数が `out.max_size()` を超えると `std::length_error` |

## 境界と注意

- **前提条件**: $n \ge 0$ とします。分母 `i` の範囲 `[l, r)` を指定する API（`floor_ranges(n, l, r)`、`sum_*(n, l, r)` など）では、`1 <= l <= r` も必要です。`l == r` や $n = 0$ の全域列挙は空です。`count_product_range` の積の範囲 `[l, r)` にこの条件は不要で、$l \le r$ であればよく、$l \le 0$ も可です。`multiple_count_ranges` は $1 \le a \le b$、`count_*` は $a, b \ge 0$ が必要です。`QuotientTable` と `QuotientArray` に負の `n` は渡さないでください。違反の多くは `assert` で検査されますが、すべてではありません（`hyperbola_sum` の `prefix_f`, `prefix_g` が正しい累積和かどうかなどは検査されません）。`NDEBUG` を定義すると `assert` の検査もなくなります。
- **`n` を超える添字**: `[l, r)` が `n + 1` を超えると、`i > n` の部分は商 0（切り上げでは $n > 0$ のとき 1）のブロックになります。総和では `i > n` の項は、床なら 0、切り上げなら $n > 0$ のとき 1（$n = 0$ なら 0）、`sum_remainders` なら $n$ です。
- **`long long` の上限 + 1**: 区間を省略した `floor_ranges(n)`、`ceil_ranges(n)`、`joint_quotient_ranges(arr)` / `(a, b)`、`multiple_count_ranges(a, b)`、`quotient_events(values)`、`quotient_sum(n, range_weight, func)` は終端 `最大値 + 1` を作るため、最大値が `LLONG_MAX` だと `std::overflow_error` になります。`n = LLONG_MAX` では `[l, r)` を明示してください。ただし `r <= LLONG_MAX` なので、添字 `LLONG_MAX` そのものは含められません。`QuotientTable(LLONG_MAX)` は使えますが、終端 `n + 1` が必要な `interval(1)`（`quotient_interval(n, 1)` も）だけは `std::overflow_error` です。
- **`__int128_t`**: 総和・個数・`sum_i()` などの既定の戻り値は `__int128_t` です。$\sum \lfloor n/i \rfloor$ は $n \ln n$ 程度なので、$n$ が $2 \times 10^{17}$ ほどで `long long` を超えます。ブロックごとの積や累積は `__int128_t` で行ってください（`b.sum_i() * b.q` は 128 bit のまま計算されます）。`T` に `long long` などを指定した変換では溢れを検査しません。`std::cout << __int128_t` は、このヘッダーが include する `Others/INT128.hpp` の `operator<<` で使えます。
- **イテレータ**: 1 回だけ走査できる入力イテレータです。`begin()` は呼ぶたびに先頭から始まります。
- **`QuotientArray`**: `table()` は const 参照なので `cache()` は呼べません。幅を何度も使う DP では、`QuotientTable` に `cache()` してから自前の `std::vector` を持ってください（ABC132 F の方式）。

## 計算量

| 処理 | 時間 | 追加メモリ |
| --- | --- | --- |
| `floor_ranges` / `ceil_ranges`（全域） | $O(\sqrt n)$（ブロック数は約 $2\sqrt n$） | $O(1)$ |
| 上の `[l, r)` 指定、`sum_*(n, l, r)` | 範囲内のブロック数に比例 | $O(1)$ |
| `joint_quotient_ranges`, `multiple_count_ranges` | 行数 $\times K$（行数は各商のブロック数の合計以下） | $O(K)$（$K$ が固定なら $O(1)$。`multiple_count_ranges` は $K = 2$） |
| `quotient_events` | `values` が $M$ 個、各 `x` の `[l, r)` 内のブロックの総数が $E$ のとき $O(M + E \log (E + 1))$（空区間では $E = 0$）。範囲を省略すると `values` を 2 回走査する | $O(E)$ |
| `QuotientTable` の各操作 | 除算数回（構築では配列を確保しない） | $O(1)$ |
| `cache()`、`quotient_values`、`QuotientArray` の構築 | $O(\sqrt n)$ | $O(\sqrt n)$ |
| `sum_*(n)`、`quotient_sum`、`hyperbola_sum` | $O(\sqrt n)$ 回の除算と関数呼び出し | $O(1)$ |
| `count_product_leq(a, b, x)` | $O(\min(a, b, \sqrt x))$（$x \le 0$ なら $O(1)$） | $O(1)$ |
| `count_product_range(a, b, l, r)` | `count_product_leq` を最大 2 回呼ぶ | $O(1)$ |
| `count_equal_quotients(a, b)` | $O(\sqrt{\max(a, b)})$ | $O(1)$ |
| `quotient_range(n)` | $O(\sqrt n)$ | 出力 $O(\sqrt n)$ |

`quotient_events` を除く列挙・総和・個数の追加メモリは $O(1)$（$K$ 個の商の同時列挙は $O(K)$）で、$n$ が大きいときは `quotient_range(n)` ではなく `floor_ranges(n)` を使います。

### 除算の最適化

$n \le 2^{52}$ で `double` が IEEE 754 の倍精度のとき（`-ffast-math` では無効）、分母 $i$ が $\lfloor\sqrt n\rfloor + 1$ 以下の除算の一部を `double` の除算で行います。使われるのは次の処理です。

- `floor_ranges` などのイテレータによる列挙と、それを使う `quotient_events`・`quotient_sum`・`sum_*(n, l, r)`・`count_equal_quotients`
- `QuotientTable::cache()` の構築
- `sum_*(n)` の専用の総和
- `count_product_leq(a, b, x)` の小さい分母の部分（$n$ は `x`。`count_product_range` も同様）

従来の `quotient_range` の vector 版と `hyperbola_sum` は整数除算のままです。商が整数ならそのまま表せ、整数でなければ最も近い整数から $1/i$ 以上離れていて、最近接丸めの誤差は $1/(2i)$ 以下です。そのため切り捨てた結果は整数除算と一致し、結果は変わりません。速さは環境に依存するため、常に速くなるとは限りません。

## 検証に使っている問題

| 問題 | 使っている機能 |
| --- | --- |
| ABC132 F | `QuotientTable`、`cache()`、`width(k)` による商のクラスごとの DP |
| ABC172 D | `floor_ranges(n)` と `sum_i()` |
| ABC230 E | `sum_quotients(n)` |
| ABC296 D | `ceil_ranges(m, 1, n + 1)` |
| JSC2021 C | `joint_quotient_ranges(a - 1, b, 1, b - a + 1)` |

ほかの機能は `tests/quotient_ranges.cpp`、`tests/quotient_table.cpp`、`tests/quotient_sums.cpp` で愚直な実装と比較しています。
