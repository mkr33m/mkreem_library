---
title: SegmentTreeBeats
documentation_of: //DataStructure/SegmentTreeBeats.hpp
---

## 概要

整数列に対して、区間の `chmin`（$a_i\leftarrow\min(a_i,x)$）、`chmax`（$a_i\leftarrow\max(a_i,x)$）、加算、代入を行い、区間の和・最小値・最大値を求めます。`chmin` と `chmax` が混ざるのが特徴で、普通の遅延セグメント木では扱えません。Segment Tree Beats（Ji Driver Segment Tree）の構成で、各節点に最大値・最小値と、それぞれの第 2 値・個数を持たせます。C++17 以降で使えます。

使う型は、操作で選びます。

| 必要な操作 | 使うもの |
| --- | --- |
| `chmin` / `chmax` を含む区間更新と、区間の和・最小・最大 | この `SegmentTreeBeats` |
| 区間加算・区間代入だけ（和・最小・最大） | [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) の `RangeAddSetSum` |
| 一点更新と区間の積 | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/SegmentTreeBeats.hpp"

int main() {
    SegmentTreeBeats<long long> seg(std::vector<long long>{5, 1, 4, 2, 3});
    seg.chmin(0, 3, 3);   // {3, 1, 3, 2, 3}
    seg.chmax(1, 5, 2);   // {3, 2, 3, 2, 3}
    seg.add(2, 5, 10);    // {3, 2, 13, 12, 13}
    seg.assign(0, 2, 7);  // {7, 7, 13, 12, 13}

    std::cout << seg.sum(0, 5) << '\n';  // 52
    std::cout << seg.min(2, 5) << '\n';  // 12
    std::cout << seg.max(0, 2) << '\n';  // 7
    std::cout << seg.get(3) << '\n';     // 12

    auto node = seg.prod(1, 4);          // 区間 [1,4) は {7, 13, 12}
    std::cout << node.sum << ' ' << node.min << ' ' << node.max << ' ' << node.len << '\n';  // 32 7 13 3
}
```

`T = int` のように値が小さい型では、区間和の型 `Sum` が既定で `long long` になります。

```cpp
#include <iostream>
#include "DataStructure/SegmentTreeBeats.hpp"

int main() {
    SegmentTreeBeats<int> seg(3, 2000000000);  // 長さ 3、全要素 2000000000
    std::cout << seg.sum(0, 3) << '\n';        // 6000000000（Sum = long long）
    seg.chmin(0, 2, -5);                       // {-5, -5, 2000000000}
    std::cout << seg.sum(0, 3) << '\n';        // 1999999990
}
```

## 操作早見表

$N$ は列の長さです。区間は半開区間 $[l,r)$ で、$0\le l\le r\le N$ を `assert` で検査します。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `SegmentTreeBeats(n, x)` | 長さ `n`、全要素 `x` の列（既定は `n = 0`、`x = T{}`） | $O(N+1)$ |
| `SegmentTreeBeats(a)` | `std::vector<T>` から構築 | $O(N+1)$ |
| `size()` / `empty()` | 長さ / 長さが $0$ か | $O(1)$ |
| `chmin(l, r, x)` | 各 $a_i$（$l\le i<r$）を $\min(a_i,x)$ にする | 償却（下記） |
| `chmax(l, r, x)` | 各 $a_i$ を $\max(a_i,x)$ にする | 償却（下記） |
| `add(l, r, x)` | 各 $a_i$ に `x` を足す（負でもよい） | 単発の最悪 $O(\log(N+2))$ |
| `assign(l, r, x)` | 各 $a_i$ を `x` にする | 単発の最悪 $O(\log(N+2))$ |
| `set(i, x)` | $a_i$ を `x` にする（`assign(i, i + 1, x)`） | 単発の最悪 $O(\log(N+2))$ |
| `get(i)` | $a_i$ を返す | $O(\log(N+2))$ |
| `prod(l, r)` | 和・最小・最大・長さの `Node` を返す | $O(\log(N+2))$ |
| `sum(l, r)` / `min(l, r)` / `max(l, r)` | `prod(l, r)` の各フィールド | $O(\log(N+2))$ |
| `all_prod()` | `prod(0, N)` と同じ `Node` | $O(1)$ |

`Node` は次の構造体です。

```cpp
struct Node {
    Sum sum{};
    T min = std::numeric_limits<T>::max(), max = std::numeric_limits<T>::lowest();
    int len = 0;
};
```

## 仕様

```cpp
template <class T = long long,
          class Sum = std::conditional_t<(sizeof(T) <= 4), long long, T>>
class SegmentTreeBeats;
```

- `T` は 64 bit 以下の符号付き整数型です。符号なし整数型や `bool` は `static_assert` で拒否します。
- `Sum` は区間和の型です。既定では、`T` が 32 bit 以下なら `long long`、64 bit なら `T` です。`T = long long` で和が $2^{63}$ 以上になり得るときは、`SegmentTreeBeats<long long, __int128>` のように `Sum` を広げてください。
- 極値に番兵を使いません。`T` の最小値・最大値も通常の値として扱えます。

### コンストラクタ

```cpp
explicit SegmentTreeBeats(int n = 0, T x = T{});
explicit SegmentTreeBeats(const std::vector<T>& a);
```

長さ $N$ は $0\le N\le 2^{31}-1$ です。負の長さや `int` に収まらない長さは `std::length_error` を送出します。節点は $2N-1$ 個だけ確保し、時間・空間とも $O(N+1)$ です。`n = 0` は空の列で、`size() == 0`、`empty()` は真です。

### 操作

```cpp
int size() const;
bool empty() const;
void chmin(int l, int r, T x);
void chmax(int l, int r, T x);
void add(int l, int r, T x);
void assign(int l, int r, T x);
void set(int i, T x);
T get(int i);
Node all_prod() const;
Node prod(int l, int r);
Sum sum(int l, int r);
T min(int l, int r);
T max(int l, int r);
```

- `get`、`prod`、`sum`、`min`、`max` は内部の遅延を降ろすため `const` ではありません。`const` なオブジェクトでは `size`、`empty`、`all_prod` だけ呼べます。
- 空区間（$l=r$）の更新は何もしません。空区間の `prod` は `Node{}`（和 $0$、`min` は `T` の最大値、`max` は `T` の最小値、`len` は $0$）で、`sum`、`min`、`max` もその値を返します。空の列の `all_prod()` も `Node{}` です。
- `get(i)` の添字は $0\le i<N$、`set(i, x)` も同じです。範囲外は `assert` で検査します。
- 複数の更新は呼んだ順に適用されます。`chmax(l, r, lo)` の後に `chmin(l, r, hi)` を呼ぶと、$lo\le hi$ のとき区間を $[lo,hi]$ に収めます。

## 計算量と前提

`add`、`assign`、`set` は、完全に被覆した節点で再帰を打ち切るので、単発の最悪時間が $O(\log(N+2))$ です。償却が必要なのは `chmin` と `chmax` で、操作列全体で見て償却されます。一般に知られている Segment Tree Beats の解析では、$N$ 要素の列に対する $Q$ 回の操作は次のとおりです（常数倍はあります）。

| 使う更新 | 全体の時間 |
| --- | --- |
| `chmin` / `chmax` と区間の和・最小・最大 | $O((N+Q)\log N)$ |
| さらに `add` を混ぜる | $O((N+Q)\log^2 N)$ |

- `chmin` / `chmax` 1 回ごとの最悪時間は $O(\log N)$ では抑えられません。償却は操作全体の合計に対するものです。
- 表の値は Segment Tree Beats の一般的な解析によるもので、この実装の計算量を個別に証明したものではありません。`assign` と `set` を混ぜたときの償却上界も、個別には確認していません。`assign` を含む操作列の正しさは、`tests/segment_variants.cpp` で素朴な配列との比較により検査しています。
- 問い合わせ（`get`、`prod`、`sum`、`min`、`max`）は、`chmin` や `chmax` のような再帰を起こさず、最悪 $O(\log(N+2))$ です。
- 各要素の値は、更新後に常に `T` に収まる必要があります。`add` の結果が `T` の範囲を外れる使い方は保証しません。一方、遅延させた加算と `chmin` / `chmax` を適用する途中で、値が一時的に `T` を超える場合は、内部で広い整数型を使って扱います（`tests/segment_variants.cpp` の極値の検査）。
- 区間和は `Sum` に収まる必要があります。収まらないと結果は保証されません。
- 範囲外の添字や区間は `assert` で検査します（`NDEBUG` では検査しません）。

## 注意

- 最小値・最大値・和以外の集約（例えば要素の種類数や任意のモノイド積）は扱えません。
- `chmin` / `chmax` が不要なら、[LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) の `RangeAddSetSum` で足ります。加算・代入の単発の最悪計算量はどちらも $O(\log(N+2))$ で、Lazy の方が保持する値が少なく、軽く動くと考えられます。
- 区間の第 2 最大値・第 2 最小値などは公開していません。

## Verify

- `chmin`、`chmax`、加算と区間和: Library Checker Range Chmin Chmax Add Range Sum（`tests/verify/segment_variants/range_chmin_chmax_add_range_sum.test.cpp`）
- 回帰: `tests/segment_variants.cpp`（素朴な配列との比較。`assign`、`set`、極値付近の加算や `chmin` / `chmax` を含む）
