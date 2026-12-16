---
title: Bidirectional Doubling
documentation_of: //Algorithm/BidirectionalDoubling.hpp
---

## 概要

遷移が置換（各頂点がちょうど 1 回ずつ行き先になる）のとき、$k$ 回進んだ先と $k$ 回戻った先、およびその間に通った頂点の値の積を $O(\log k)$ で求めます。内部では正方向の `Doubling` と、逆置換に対する `Doubling` を 1 つずつ持ちます。

- 向きを `int64_t` の符号で切り替える: `to(v,k)`, `jump(v,k)`, `prod(v,k)`（$k<0$ が逆方向）
- 向きを関数名で指定し、回数に `uint64_t` 全域を使う: `to_forward`, `to_backward` など
- 置換でない、または逆方向が不要なら `Doubling` を使ってください。

## 使用例

```cpp
#include "Algorithm/BidirectionalDoubling.hpp"

BidirectionalDoubling<> db({1, 2, 0}, UINT64_MAX);   // 0 -> 1 -> 2 -> 0
int u = db.to(0, -1);                // 2（1 回戻る）
int v = db.to_forward(0, 4);         // 1
int w = db.to_backward(1, 4);        // 0

constexpr auto add = [](int a, int b) { return a + b; };
constexpr auto zero = [] { return 0; };
BidirectionalDoubling<int, add, zero> agg({1, 2, 0}, {10, 20, 30}, 100);
auto [dest, sum] = agg.jump(0, -2);  // dest = 1, sum = 10 + 30 = 40（0 -> 2 -> 1 と戻る）
int fwd = agg.prod_forward(0, 2);    // 30（頂点 0, 1 の値）
```

## 構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
class BidirectionalDoubling;

explicit BidirectionalDoubling(const std::vector<int>& P, uint64_t max_k = (1ULL << 60) - 1);
BidirectionalDoubling(P, const std::vector<S>& V,  uint64_t max_k = (1ULL << 60) - 1);
BidirectionalDoubling(P, const std::vector<S>& A, const std::vector<S>& B,
                      uint64_t max_k = (1ULL << 60) - 1);
```

- `P` は $0..N-1$ の置換です。$-1$、範囲外、重複は `std::invalid_argument` です。
- 値の与え方は 2 通りです。`V` は両方向に共通で、`A`, `B` を渡すと正方向は `A`、逆方向は `B` を使います。長さは $N$ に揃えてください（不一致は `std::invalid_argument`）。
- 積は、動き始める頂点の値を、進んだ順に左から `op` で結合します。逆方向の値は「正方向の積の逆順や逆元」ではなく、`B` の値を並べたものです。非可換でも順序は保たれます。
- `max_k` の意味と、段数・メモリ・オーバーフローの注意は `Doubling` と同じです（符号付き加算のオーバーフローは値次第、`unsigned` 加算は $2^w$ を法とする剰余）。正逆の 2 つの `Doubling` を持つため、メモリは同じ `max_k` の `Doubling` の約 2 倍です。

## 操作

| 操作 | 意味 |
| --- | --- |
| `size()`, `max_k()` | 頂点数、現在の上限 |
| `reserve(k)` | 両方向の上限を $k$ まで広げる |
| `next_vertex(v)`, `prev_vertex(v)` | 1 つ後・1 つ前の頂点 |
| `to_forward(v,k)`, `to_backward(v,k)` | $k$ 回進んだ・戻った先 |
| `jump_forward(v,k)`, `jump_backward(v,k)` | モノイド版は `pair(移動先, 積)`、そうでなければ移動先 |
| `prod_forward(v,k)`, `prod_backward(v,k)` | 通った $k$ 頂点の積（モノイド版） |
| `prod_forward(v,l,r)`, `prod_backward(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積（モノイド版） |
| `to(v,k)`, `jump(v,k)`, `prod(v,k)` | `int64_t` の $k$ の符号で向きを決める。$k<0$ なら $\lvert k\rvert$ 回戻る |

- 回数が `max_k()` を超える、または頂点が範囲外なら `std::out_of_range` です。区間の $l>r$ は `std::invalid_argument` です。これらの検査は内部の `Doubling` のものです。
- `to`, `jump`, `prod` に渡す回数は `int64_t` です。`INT64_MIN`（大きさ $2^{63}$）も扱えますが、それを超える回数が必要なら `*_forward`, `*_backward` を使います（符号付きの引数に大きな `uint64_t` を渡すと負数に変換されます）。
- `to(v, 0)` は $v$ のままで、積は `e()` です。
- 問い合わせの頂点 $v$ に $-1$ を渡すと、内部の `Doubling` の吸収状態として扱われ、移動先は $-1$、積は `e()` です（範囲外ではありません）。置換 `P` の要素に $-1$ は使えません。
- 空の置換（$N=0$）は構築できます。問い合わせられるのは $v=-1$ だけです。

## 計算量

`max_k` を $K$ とおくと、構築は時間・空間とも $O(N(1+\log(K+1)))$（$K=0$ でも各向き 1 段あるため $N$ に比例）、演算とコピーは定数時間とします。問い合わせは $O(1+\operatorname{popcount}(k))$、区間積は $O(1+\log(r+1))$ です。

## 使い所

[ABC013 D](https://atcoder.jp/contests/abc013/tasks/abc013_4)（あみだくじを $D$ 回繰り返した後の位置）のように、置換の累乗を各頂点について求める問題で使えます。この問題を使った検証が `tests/verify/doubling/` にあります。
