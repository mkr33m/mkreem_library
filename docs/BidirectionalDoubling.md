---
title: Bidirectional Doubling
documentation_of: //Algorithm/BidirectionalDoubling.hpp
---

## 概要

遷移が置換（各頂点がちょうど 1 回ずつ行き先になる）のとき、$k$ 回進んだ先と $k$ 回戻った先、およびその間に通った頂点の値の積を求めます。置換をサイクルに分解し、各頂点のサイクル内の添字で移動するので、移動だけなら表を持たず $O(1)$ です。

- 移動だけ: `BidirectionalDoubling<>`。構築 $O(N)$、`to_forward`, `to_backward` などが $O(1)$
- 積も求める: `BidirectionalDoubling<S,op,e>`。積の表を段ごとに持ち、積の問い合わせは $O(1+\operatorname{popcount}(k))$
- 向きを `int64_t` の符号で切り替える: `to(v,k)`, `jump(v,k)`, `prod(v,k)`（$k<0$ が逆方向）
- 向きを関数名で指定し、回数に `uint64_t` 全域を使う: `to_forward`, `to_backward` など
- 置換でない、終端 $-1$ がある、または逆方向が不要なら [Doubling](https://mkr33m.github.io/mkreem_library/Algorithm/Doubling.hpp.html) を使ってください。置換でない一般の遷移の累乗は [FunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraph.hpp.html) が $O(1+\log N)$ で扱えます。

## 使用例

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "Algorithm/BidirectionalDoubling.hpp"

int add(int a, int b) { return a + b; }
int zero() { return 0; }

int main() {
    // 移動だけ: 0 -> 1 -> 2 -> 0。max_k に UINT64_MAX を渡しても表は作られない
    BidirectionalDoubling<> db({1, 2, 0}, UINT64_MAX);
    std::cout << db.to(0, -1) << '\n';                 // 2（1 回戻る）
    std::cout << db.to_forward(0, 4) << '\n';          // 1
    std::cout << db.to_backward(1, 4) << '\n';         // 0
    std::cout << db.to_forward(0, UINT64_MAX) << '\n'; // 0（2^64-1 は 3 の倍数）

    // 値が両方向で共通
    BidirectionalDoubling<int, add, zero> agg({1, 2, 0}, {10, 20, 30}, 100);
    auto [dest, sum] = agg.jump(0, -2);                // 0 -> 2 -> 1 と戻る
    std::cout << dest << ' ' << sum << '\n';           // 1 40（10 + 30）
    std::cout << agg.prod_forward(0, 2) << '\n';       // 30（頂点 0, 1 の値）

    // 方向別の値: 正方向は A、逆方向は B
    BidirectionalDoubling<int, add, zero> asym({1, 2, 0}, {1, 2, 3}, {100, 200, 300}, 10);
    std::cout << asym.prod_forward(0, 1, 3) << '\n';   // 5（訪問順の [1,3) は頂点 1, 2 の A: 2 + 3）
    std::cout << asym.prod_backward(0, 2) << '\n';     // 400（頂点 0, 2 の B: 100 + 300）
}
```

出力は 2, 1, 0, 0, `1 40`, 30, 5, 400 の順です。

## 構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
class BidirectionalDoubling;

explicit BidirectionalDoubling(const std::vector<int>& P, uint64_t max_k = (1ULL << 60) - 1);   // S = void
BidirectionalDoubling(P, const std::vector<S>& V,  uint64_t max_k = (1ULL << 60) - 1);
BidirectionalDoubling(P, const std::vector<S>& A, const std::vector<S>& B,
                      uint64_t max_k = (1ULL << 60) - 1);
```

- `P` は $0..N-1$ の置換です。$-1$、範囲外、重複は `std::invalid_argument` です。
- 値の与え方は 2 通りです。`V` は両方向に共通で、`A`, `B` を渡すと正方向は `A`、逆方向は `B` を使います。長さは $N$ に揃えてください（不一致は `std::invalid_argument`）。値を渡すのはモノイド版だけで、`S = void` では値配列を取るコンストラクタを使えません（コンパイルエラー）。
- 積は、動き始める頂点の値を、進んだ順に左から `op` で結合します。逆方向の値は「正方向の積の逆順や逆元」ではなく、`B` の値を並べたものです。非可換でも順序は保たれます。`op` は結合的で、`e()` が単位元です。`S` は既定構築できなくても構いません。
- `max_k` は受け付ける回数の上限です。移動だけの版では表を作らないので `UINT64_MAX` を渡してもコストは変わりません。モノイド版では $\max(1,\lceil\log_2(K+1)\rceil)$ 段（$K$ は `max_k`）の積の表を作ります。
- 値型のオーバーフローは値次第で起こりえます（符号付き整数の加算では必ず起こるわけではありません）。`unsigned` 型の加算は数学上の和ではなく $2^w$ を法とする剰余です。

## 操作

| 操作 | 意味 |
| --- | --- |
| `size()`, `max_k()` | 頂点数、現在の上限 |
| `reserve(k)` | 上限を $k$ まで広げる。モノイド版は両方向の表を足す。上限は小さくならない |
| `next_vertex(v)`, `prev_vertex(v)` | 1 つ後・1 つ前の頂点 |
| `to_forward(v,k)`, `to_backward(v,k)` | $k$ 回進んだ・戻った先 |
| `jump_forward(v,k)`, `jump_backward(v,k)` | モノイド版は `pair(移動先, 積)`、そうでなければ移動先 |
| `prod_forward(v,k)`, `prod_backward(v,k)` | 通った $k$ 頂点の積（モノイド版） |
| `prod_forward(v,l,r)`, `prod_backward(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積（モノイド版） |
| `to(v,k)`, `jump(v,k)`, `prod(v,k)` | `int64_t` の $k$ の符号で向きを決める。$k<0$ なら $\lvert k\rvert$ 回戻る |

- 回数が `max_k()` を超える、または頂点が $-1$ 未満か $N$ 以上なら `std::out_of_range` です。区間の $l>r$ は `std::invalid_argument` です。移動だけの版でも `max_k()` の検査はあります。
- `to`, `jump`, `prod` に渡す回数は `int64_t` です。`INT64_MIN`（大きさ $2^{63}$）も扱えますが、`max_k()` が $2^{63}$ 以上であることが必要です。それを超える回数は `*_forward`, `*_backward` を使います（符号付きの引数に大きな `uint64_t` を渡すと負数に変換されます）。
- `to(v, 0)` は $v$ のままで、積は `e()` です。
- 問い合わせの頂点 $v$ に $-1$ を渡すと、移動先は $-1$、積は `e()` です（範囲外ではありません）。置換 `P` の要素に $-1$ は使えません。
- 空の置換（$N=0$）は構築できます。問い合わせられるのは $v=-1$ だけです。
- 区間積 `prod_forward(v,l,r)` は、$l$ 回動いた頂点から $r-l$ 個の積を取ります。上限の検査は $r$ に対して行います。

## 計算量

`max_k` を $K$ とおきます。演算とコピーは定数時間で、例外を投げないものとします。

| | 移動だけ | モノイド版 |
| --- | --- | --- |
| 構築（時間・空間） | $O(N)$ | $O(N(1+\log(K+1)))$ |
| 移動（`to_*`, `next_vertex` など） | $O(1)$ | $O(1)$ |
| `jump`, `prod` | | $O(1+\operatorname{popcount}(k))$ |
| 区間積 $[l,r)$ | | $O(1+\operatorname{popcount}(r-l))$ |
| `reserve(k)` | $O(1)$ | 増える段 1 つにつき $O(N)$ |

- モノイド版の表は、置換のサイクルごとに頂点を連続して並べ、各段で「そこから $2^j$ 個」の積を持つだけで、行き先の表は持ちません。移動先はサイクル内の添字を $k \bmod (\text{サイクル長})$ だけずらして求めるので、$k$ が $2^{64}$ に近くても $O(1)$ です。
- $K=0$ でもモノイド版は各向き 1 段（値の配列）を持つので、空間は $N$ に比例します。
- $j+1$ 段目は、$j$ 段目の「その頂点から $2^j$ 個」の積に、サイクル内で $2^j$ 個先（サイクル長で割った余りだけ進んだ位置）の $j$ 段目の積を `op` で右から結合して作ります。逆方向も同様に、逆向きの訪問順で結合します。

## 使い所

[ABC013 D](https://atcoder.jp/contests/abc013/tasks/abc013_4)（あみだくじを $D$ 回繰り返した後の位置）のように、置換の累乗を各頂点について求める問題で使えます。この問題を使った検証が `tests/verify/doubling/abc013_4.test.cpp` にあり、`to_forward` で $D$ 回進んだ先を求め、`to_backward` で戻して確認しています。
