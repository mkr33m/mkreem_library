---
title: TwoPointers
documentation_of: //Algorithm/TwoPointers.hpp
---

## 概要

列の連続部分区間 $[l,r)$ を、尺取り法で走査します。要素の追加と削除は合計 $O(n)$ 回です。各左端 $l$ について、条件を満たす最大の右端と最小の右端、条件を満たす区間の個数、最長・最短の区間を求められます。列そのものは渡しません。区間の状態を更新する `add(i)` / `remove(i)` と、条件の判定をラムダで渡します。円環にも対応します。C++17 以降で使えます。

関数は条件の向きで選びます。区間を縮めても条件が保たれるか、広げても保たれるかで決まります。

| 条件の向き | 例 | 使うもの |
| --- | --- | --- |
| 区間を縮めても成り立つ | 非負の和が $B$ 以下、種類数が $k$ 以下、重複がない、正整数列の gcd が $1$ より大きい | `max_right_all`、`count_subarrays`、`longest_subarray` |
| 区間を広げても成り立つ | 非負の和が $B$ 以上、特定の値を含む | `min_right_all`、`shortest_subarray` |

文字列や `std::vector` の「種類数が $k$ 以下」「重複がない」は、`max_right_at_most_k` / `max_right_distinct` が専用です。条件が単調でないと結果は不正になります。検査はありません。

長さが固定の窓の最小・最大は [SlidingWindow](https://mkr33m.github.io/mkreem_library/Algorithm/SlidingWindow.hpp.html) を使います。更新を挟みながら任意の $L$ から調べるときは、[Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) の `max_right` / `min_left` を使います。

## 使用例

### 和の条件

和が $6$ 以下の区間は縮めても成り立つので `max_right_all` 系、$6$ 以上の区間は広げても成り立つので `min_right_all` 系です。状態 `sum` は空から始まり、呼び出しごとに空へ戻るので、同じラムダを続けて使えます。

```cpp
#include <utility>
#include <vector>
#include "Algorithm/TwoPointers.hpp"

int main() {
    const std::vector<int> a = {2, 5, 1, 3, 2};
    const int n = int(a.size());

    long long sum = 0;                        // 状態: 現在の区間 [l, r) の和
    auto add = [&](int i) { sum += a[i]; };
    auto remove = [&](int i) { sum -= a[i]; };

    // 和が 6 以下（縮めても成り立つ）。can_add(i) は i を右に足した後の判定
    auto can_add = [&](int i) { return sum + a[i] <= 6; };
    std::vector<int> hi = max_right_all(n, can_add, add, remove);            // {1, 3, 5, 5, 5}
    long long count = count_subarrays(n, can_add, add, remove);              // 9
    std::pair<int, int> longest = longest_subarray(n, can_add, add, remove); // {2, 5}

    // 和が 6 以上（広げても成り立つ）。ok() は現在の非空区間の判定
    auto ok = [&] { return sum >= 6; };
    std::vector<int> lo = min_right_all(n, ok, add, remove);                 // {2, 3, 5, -1, -1}
    std::pair<int, int> shortest = shortest_subarray(n, ok, add, remove);    // {0, 2}
}
```

`hi[2] = 5` は、$l=2$ から $[2,5)$ = `{1, 3, 2}`（和 $6$）まで伸ばせるという意味です。`lo[3] = -1` は、$l=3$ では末尾まで足しても和が $6$ に届かないという意味です。最長・最短が複数あるときは、左端が最小のものを返します。

### SWAG と組み合わせる

gcd や最大値のように逆演算がない状態は、`remove` で戻せません。キューの全体積を保てる [SWAG](https://mkr33m.github.io/mkreem_library/DataStructure/SWAG.hpp.html) に任せます。`add` は `push`、`remove` は `pop` に対応します。モノイドの定義は [Monoid](https://mkr33m.github.io/mkreem_library/Others/Monoid.hpp.html) の `monoid::Gcd` を使い、Segtree などと共用できます。

```cpp
#include <vector>
#include "Algorithm/TwoPointers.hpp"
#include "DataStructure/SWAG.hpp"
#include "Others/Monoid.hpp"

int main() {
    using M = monoid::Gcd<int>;               // op = gcd、e() = 0
    const std::vector<int> a = {6, 10, 15, 7, 21};
    SWAG<M::S, M::op, M::e> q;                // 現在の区間の gcd

    // gcd が 1 より大きい区間（正整数列なら縮めても成り立つ。0 を含むと [0, 2] → [0] で崩れる）
    auto can_add = [&](int i) { return M::op(q.prod(), a[i]) > 1; };
    auto add = [&](int i) { q.push(a[i]); };
    auto remove = [&](int) { q.pop(); };

    std::vector<int> right = max_right_all(int(a.size()), can_add, add, remove);
    // {2, 3, 3, 5, 5}。q は空に戻る
}
```

`q.prod()` は区間の要素を添字の昇順に結んだ積です。非可換な積（文字列の連結、関数合成など）でも、そのまま使えます。

### 円環

`circular = true` を渡すと、末尾の次を先頭とみなします。返す右端は折り返さず、非空の解については $l<r\le l+n$ の範囲です。解がないときは、最大版（`max_right_all`）は $l$、最小版（`min_right_all`）は $-1$ です。

```cpp
#include <utility>
#include <vector>
#include "Algorithm/TwoPointers.hpp"

int main() {
    const std::vector<int> a = {5, 1, 1, 1, 4};
    const int n = int(a.size());
    long long sum = 0;
    auto add = [&](int i) { sum += a[i]; };
    auto remove = [&](int i) { sum -= a[i]; };
    auto ok = [&] { return sum >= 8; };

    std::vector<int> line = min_right_all(n, ok, add, remove);                // {4, -1, -1, -1, -1}
    std::vector<int> ring = min_right_all(n, ok, add, remove, true);          // {4, 6, 6, 6, 6}
    std::pair<int, int> best = shortest_subarray(n, ok, add, remove, true);   // {4, 6}
    // {4, 6} は a[4] と a[0]（折り返し）で、和は 4 + 5 = 9
}
```

### 種類数と重複なし

`std::string` はバイト単位、`std::vector<T>` は座標圧縮してから調べます。結果は最大の右端の列で、`count_subarrays(right)` や `longest_subarray(right)` で集計できます。

```cpp
#include <string>
#include <utility>
#include <vector>
#include "Algorithm/TwoPointers.hpp"

int main() {
    std::vector<long long> a = {10, 20, 10, 30, 20};
    std::vector<int> kinds = max_right_at_most_k(a, 2);      // {3, 3, 4, 5, 5}
    std::pair<int, int> best = longest_subarray(kinds);      // {0, 3}
    long long count = count_subarrays(kinds);                // 10

    std::string s = "abcab";
    std::vector<int> distinct = max_right_distinct(s);       // {3, 4, 5, 5, 5}
    std::pair<int, int> longest = longest_subarray(distinct); // {0, 3}
}
```

## 操作早見表

$n$ は列の長さ、`right` は各 $l$ の右端の列です。区間はすべて半開区間 $[l,r)$ です。

| 関数 | 戻り値 | 仕様 |
| --- | --- | --- |
| `max_right_all(n, can_add, add, remove, circular = false)` | `std::vector<int>` | `right[l]` は条件を満たす最大の $r$（$r\ge l$）。単体でも足せなければ $r=l$。 |
| `min_right_all(n, ok, add, remove, circular = false)` | `std::vector<int>` | `right[l]` は `ok()` を満たす最小の $r$（$r>l$）。なければ $-1$。 |
| `count_subarrays(n, can_add, add, remove, circular = false)` | `long long` | `max_right_all` と同じ条件を満たす非空区間の数。 |
| `longest_subarray(n, can_add, add, remove, circular = false)` | `std::pair<int, int>` | `max_right_all` と同じ条件の最長区間 `{l, r}`。なければ `{-1, -1}`。 |
| `shortest_subarray(n, ok, add, remove, circular = false)` | `std::pair<int, int>` | `min_right_all` と同じ条件の最短区間 `{l, r}`。なければ `{-1, -1}`。 |
| `max_right_at_most_k(a, k)` | `std::vector<int>` | $[l,r)$ の種類数が $k$ 以下になる最大の $r$。 |
| `max_right_distinct(a)` | `std::vector<int>` | $[l,r)$ に重複がない最大の $r$。 |
| `count_subarrays(right)` | `long long` | $\sum_l (\mathrm{right}[l]-l)$。`max_right_*` の結果用。 |
| `longest_subarray(right)` | `std::pair<int, int>` | `max_right_*` の結果から最長区間を求める。 |
| `shortest_subarray(right)` | `std::pair<int, int>` | `min_right_all` の結果から最短区間を求める。 |

## コールバック

| 名前 | 呼ばれ方 |
| --- | --- |
| `can_add(i)` | 現在の区間 $[l,r)$ の右に $i$ を足した区間が条件を満たすかを返します。状態は変更しません。 |
| `ok()` | 現在の非空区間が条件を満たすかを返します。状態は変更しません。 |
| `add(i)` | 区間の右端に $i$ を追加します。 |
| `remove(i)` | 区間の左端 $i$ を削除します。追加した順に、先頭から削除されます。 |

- 状態は空から始まり、呼び出しが終わると空に戻ります。円環で右端が $n$ を超えた分も、終了時に `remove` で取り除きます。初期状態が空でないと結果が不正になります。
- `add` と `remove` に渡す添字は常に $0\le i<n$ です。円環では折り返した後の添字です。区間の長さが $n$ に達すると、それ以上 `add` しません。同じ添字が同時に 2 つ入ることはありません。
- `max_right_all` 系で単体 $i=l$ すら足せないときは、`add` も `remove` も呼ばずに次の $l$ へ進みます。
- コールバックはコピーされず、渡したオブジェクト自身が呼ばれます。状態を持つラムダでかまいません。関数ポインタも渡せます。

## 仕様

```cpp
template <class CanAdd, class Add, class Remove>
std::vector<int> max_right_all(int n, CanAdd&& can_add, Add&& add, Remove&& remove,
                               bool circular = false);
template <class Ok, class Add, class Remove>
std::vector<int> min_right_all(int n, Ok&& ok, Add&& add, Remove&& remove,
                               bool circular = false);
```

`max_right_all` と `min_right_all` は、条件の向き、空区間の扱い、解なしの扱いが違います。

| | `max_right_all` 系 | `min_right_all` 系 |
| --- | --- | --- |
| 条件 | 区間を縮めても成り立つ | 区間を広げても成り立つ |
| 判定 | `can_add(i)`: $i$ を足した後の区間 | `ok()`: 現在の区間 |
| 空区間 | 常に許す。`right[l] == l` なら $a[l]$ 単体で不可 | 判定しない。必ず 1 要素以上を足してから `ok()` を呼ぶ |
| 解なし | なし | `right[l] == -1` |
| 最長・最短 | `longest_subarray` | `shortest_subarray` |

`min_right_all` は空区間を調べません。$a[l]$ 単体が条件を満たすなら、`right[l] = l + 1` です。

`count_subarrays` と `longest_subarray` は `max_right_all` と、`shortest_subarray` は `min_right_all` と、同じ条件を使います。`count_subarrays` は $\sum_l (\mathrm{right}[l]-l)$ です。最長・最短は長さを比べて、同じなら左端が最小の区間を選びます。答えは半開区間 `{l, r}`、長さは `r - l` です。

### 円環

`circular = true` のとき、添字 $n-1$ の次を $0$ として扱います。

- 区間の長さは $n$ までです。右端は折り返さず、`right[l]` は $l+n$ 以下で返します。$r>n$ の区間 $[l,r)$ は、末尾から先頭にまたがります。実際の要素は `i % n` です。
- `count_subarrays` は開始位置ごとに数えます。長さ $n$ の区間（円全体）は、開始位置の違う $n$ 通りを別々に数えます。全区間が条件を満たすなら $n^2$ です。非円環では $n(n+1)/2$ です。
- 右端が最大で $2n-1$ になるので、$2n-1$ が `int` に収まる必要があります（`n <= INT_MAX / 2 + 1`、`assert`）。

### 種類数と重複なし

```cpp
template <class Sequence> std::vector<int> max_right_at_most_k(const Sequence& a, int k);
template <class Sequence> std::vector<int> max_right_distinct(const Sequence& a);
```

- `Sequence` は `std::string_view` に変換できる型（`std::string`、`std::string_view`、文字列リテラル）か、`std::vector<T>` です。`T` は `<` で比較できる型（`int`、`long long`、`std::string` など）です。`std::array` や `std::deque` は渡せません。
- 文字列は `unsigned char` の 256 種類として扱います。UTF-8 の多バイト文字は、1 バイトずつが別の種類です。
- `std::vector<T>` は [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) の `compress` で順位に置き換えてから走査します。
- `max_right_at_most_k` の `k` は $k\ge 0$ が必要です（`assert`）。$k=0$ ではすべて `right[l] == l`、$k$ が列全体の種類数以上ならすべて $n$ です。
- 空の列には空の列を返します。
- 列の長さは `int` に収まる必要があります（`assert`）。

### 最長・最短・個数の集計

`count_subarrays`、`longest_subarray`、`shortest_subarray` のコールバック版は、右端の列を作りません。追加領域は $O(1)$ です。すでに `right` があるなら、`right` を受け取る版を使います。`max_right_all`、`max_right_at_most_k`、`max_right_distinct` の結果には `count_subarrays(right)` と `longest_subarray(right)`、`min_right_all` の結果には `shortest_subarray(right)` を使います。`min_right_all` の結果を `count_subarrays(right)` に渡してはいけません。$-1$ の有無によらず、最小の右端の列では $r-l$ が条件を満たす区間の個数を表さないためです。

## 計算量と制約

| 項目 | 内容 |
| --- | --- |
| `n` | `int` で $n\ge 0$（`assert`）。円環は $2n-1$ が `int` に収まること |
| `add` / `remove` | それぞれ高々 $n$ 回。円環は高々 $2n$ 回 |
| `can_add` / `ok` | 高々 `add` の回数 $+\,n$ 回 |
| 時間 | コールバックの合計時間 $+\,O(n)$ |
| 追加領域 | `max_right_all` / `min_right_all` は長さ $n$ の結果。集計の関数は $O(1)$（状態は除く） |
| `max_right_at_most_k` / `max_right_distinct` | 走査は $O(n)$。結果のほかに、文字列は 256 要素の表、`std::vector<T>` は長さ $n$ の表を使う。`std::vector<T>` は圧縮が加わり、一般に $O(n\log n)$（整数型では線形に近い方法を使う場合がある） |

## アルゴリズムの要点

状態は常に $[l,r)$ だけを表します。$l$ を進めるときは `remove(l)`、$r$ を進めるときは `add(i)` を呼びます。条件が単調なので、走査中の内部の右端 $r$ は減りません。返り値の `right` は、`min_right_all` の $-1$ を含むため、非減少とは限りません。$r$ は戻らず、$l$ と $r$ は高々 $n$ 回（円環では $2n$ 回）しか進みません。

`max_right_all` 系は、`can_add(r)` が真の間 $r$ を進めます。止まったところが `right[l]` です。単体の $a[l]$ すら足せないときは、追加も削除もせずに次の $l$ へ進みます。円環では、コールバックに折り返した添字を渡します。`min_right_all` 系は、状態が空なら 1 要素を足してから、`ok()` が真になるまで $r$ を進めます。末尾まで進んでも偽なら $-1$ です。

## 注意

- 負の値を含む和のように、単調でない条件は扱えません。向きが逆の条件（`min_right_all` に、縮めても成り立つ条件など）を渡すと、結果は不正です。
- 和には、足し込んだ後の値が収まる型（`long long` など）を使います。個数は最大 $n(n+1)/2$（円環は $n^2$）なので `long long` です。
- 和がちょうど $X$ の区間の個数は、非負整数の列では、「和が $X$ 以下の個数 $-$ 和が $X-1$ 以下の個数」で数えられます。
- `can_add` と `ok` は状態を変更しません。変更すると走査が崩れます。
- `remove` で戻せない演算（gcd、最大値など）は、使用例のように SWAG に載せます。

## Verify

- 最短区間: AOJ DSL_3_A（`tests/verify/two_pointers/DSL_3_A.test.cpp`）。`shortest_subarray` で和が $S$ 以上の最短区間を求めます。解なしの `{-1, -1}` は `r - l` が $0$ です。
- 種類数: 典型 90 問 034（`tests/verify/two_pointers/typical90_ah.test.cpp`）。`longest_subarray(max_right_at_most_k(a, k))` を使います。
- 円環と個数: 典型 90 問 076（`tests/verify/two_pointers/typical90_bx.test.cpp`）。円環の `count_subarrays` を 2 回呼び、上限 $X$ 以下の個数と $X-1$ 以下の個数の差から、和がちょうど $X$ の区間の有無を調べます。
- 回帰テスト: `tests/two_pointers.cpp`（全区間の素朴な探索との比較、空区間、同点、円環、非可換な積の SWAG、種類数と重複なしの乱数テスト）、`tests/monoid_structures.cpp`（`monoid::Gcd` と SWAG の組み合わせ）。
