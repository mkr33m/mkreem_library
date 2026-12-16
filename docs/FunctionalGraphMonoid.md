---
title: Functional Graph Monoid
documentation_of: //Graph/FunctionalGraphMonoid.hpp
---

## 概要

関数グラフ（各頂点の行き先がちょうど 1 つ）で、$v$ から $k$ 回動くあいだに通る頂点の値のモノイド積を求めます。$k$ は $2^{64}-1$ まで使えます。非可換な演算でも構いません。

- 逆元がない演算（最小値、行列積、関数合成など）で、大きな $k$ を扱う: `FunctionalGraphMonoid`
- 逆元がある（和、XOR、群の積など）: 前計算のメモリが小さい `FunctionalGraphGroup` も使えます。
- 終端 $-1$ がある、または $k$ が小さい: `Doubling`
- 移動先だけ、サイクル情報だけが必要: `FunctionalGraph`

経路を「サイクルに入るまでの部分」「サイクルの整数周回」「余り」の 3 つに分けて、周回は同じ積の繰り返し二乗で計算します。

## 使用例

```cpp
#include "Graph/FunctionalGraphMonoid.hpp"

constexpr auto add = [](unsigned long long a, unsigned long long b) { return a + b; };
constexpr auto zero = [] { return 0ULL; };
FunctionalGraphMonoid<unsigned long long, add, zero> fg({1, 2, 1}, {10, 20, 30});
// 0 -> 1 -> 2 -> 1 -> 2 -> ...
auto [v, sum] = fg.jump(0, 5);        // v = 1, sum = 10+20+30+20+30 = 110
auto part = fg.prod(0, 1, 3);         // 50（訪問順 [1,3) の頂点 1, 2 の値 20+30）
auto zero_step = fg.prod(0, 0);       // 0（単位元）
```

## 構築

`FunctionalGraphMonoid<S,op,e>(P, V)` または `build(P, V)` です。

- $P_i$ は $0\le P_i<N$（$-1$ は不可）で、外れると `std::invalid_argument` です。`V.size() != P.size()` も `std::invalid_argument` です。
- `op` は結合的で、`e()` が単位元です。交換法則は不要で、`S` は既定構築できなくても構いません。
- 演算とコピーは定数時間とします。

## 操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `graph()` | 分解済みの `FunctionalGraph`（const 参照）。サイクルや距離の問い合わせに使う | $O(1)$ |
| `to(v,k)` | $k$ 回移動した先 | $O(1+\log N)$ |
| `prod(v,k)` | 通った最初の $k$ 頂点（$v$ を含み移動先を含まない）の積 | $O(1+\log N+\log(k/c+1))$ |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積 | 同上 |
| `jump(v,k)` | `pair(移動先, 積)` | 同上 |

（$c$ はサイクルの長さ。）

- 回数は `uint64_t` で、符号付きの負数を渡すと大きな値に変換されます。0 回の積は `e()` です。
- $l>r$ は `std::invalid_argument`、頂点が範囲外なら `std::out_of_range` です。
- 積は訪問順に `op(左, 右)` で結合します。サイクルに入った後の周回も、入った位置から始まる積を使うため順序が保たれます。
- $N=0$ のグラフは構築できますが、問い合わせられる頂点がありません。

## 計算量

内部に `Doubling`（上限 $N$）と `FunctionalGraph` を持ち、構築時間・空間は $N\ge1$ のとき $O(N(1+\log N))$ です（$N=1$ でも 1 段あります。$N=0$ は別扱いで $O(1)$）。サイクルの周回は $O(\log(k/c+1))$ 回の `op` で処理するため、$k$ が大きくても 64 段の表は不要です。

## 注意

$k$ が巨大なとき、積に現れる値の個数も巨大になります。`long long` の和などでは、値次第で符号付きオーバーフロー（未定義動作）が起こりえます（必ず起こるわけではありません）。`unsigned long long` の加算は数学上の正確な和ではなく $2^{64}$ を法とする剰余です。剰余でよい問題か、mod 付きの値の型にだけ使ってください。

ABC241 E のような問題（周期がある足し算）は `FunctionalGraphMonoid` で解けます。検証用のコードは `tests/verify/doubling/abc241_e.test.cpp` にあります。
