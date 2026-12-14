---
title: Functional Graph Group
documentation_of: //Graph/FunctionalGraphGroup.hpp
---

## 概要

関数グラフ（各頂点の行き先がちょうど 1 つ）で、$v$ から $k$ 回動くあいだに通る頂点の値の積を、値が**群**（逆元がある）の場合に求めます。$k$ は $2^{64}-1$ まで使えます。非可換でも構いません。

- 値の積を求める演算に逆元がある（和、XOR、乗法群、置換や可逆な関数の合成など）: `FunctionalGraphGroup`。値に関する前計算は $O(N)$ 時間・空間で済みます。
- 逆元がない（最小値、一般の行列積など）: `FunctionalGraphMonoid`
- 移動先だけ、サイクル情報だけ: `FunctionalGraph`

流入木では「頂点からサイクルの入口までの積」を右から割って、サイクルでは「サイクルの先頭からの累積積」の左側の逆元を掛けて区間積を作ります。周回は同じ積の繰り返し二乗です。

## 使用例

```cpp
#include "Graph/FunctionalGraphGroup.hpp"

constexpr auto add = [](long long a, long long b) { return a + b; };
constexpr auto zero = [] { return 0LL; };
constexpr auto inv = [](long long x) { return -x; };
FunctionalGraphGroup<long long, add, zero, inv> fg({1, 2, 1}, {10, 20, 30});
// 0 -> 1 -> 2 -> 1 -> 2 -> ...
auto [v, sum] = fg.jump(0, 5);        // v = 1, sum = 10+20+30+20+30 = 110
long long part = fg.prod(0, 2, 4);    // 50（訪問順 [2,4) の頂点 2, 1 の値 30+20）
```

## 構築

`FunctionalGraphGroup<S,op,e,inv>(P, V)` または `build(P, V)` です。

- $P_i$ は $0\le P_i<N$（$-1$ は不可）で、外れると `std::invalid_argument` です。`V.size() != P.size()` も `std::invalid_argument` です。
- `op` は結合的です。`e()` は左右どちらから掛けても変わらない単位元で、`inv(a)` は `op(a, inv(a)) == op(inv(a), a) == e()` を満たす両側逆元とします。交換法則は不要で、`S` は既定構築できなくても構いません。
- 演算・逆元・コピーは定数時間とします。

## 操作

| 操作 | 内容 |
| --- | --- |
| `size()` | 頂点数 |
| `graph()` | 分解済みの `FunctionalGraph`（const 参照） |
| `to(v,k)` | $k$ 回移動した先 |
| `prod(v,k)` | 通った最初の $k$ 頂点（$v$ を含み移動先を含まない）の積 |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積 |
| `jump(v,k)` | `pair(移動先, 積)` |

- 回数は `uint64_t` で、符号付きの負数を渡すと大きな値に変換されます。0 回の積は `e()` です。
- $l>r$ は `std::invalid_argument`、頂点が範囲外なら `std::out_of_range` です。
- 積は訪問順に `op(左, 右)` で結合します。

## 計算量

`FunctionalGraph` の補助表を含む構築時間・空間は、サイクルから最も遠い頂点の距離を $D$ として $O(N(1+\log(D+1)))$ です（$D=0$ でも線形の表とサイクルの分解があります）。集計値に関する前計算は $O(N)$ 時間、保持する値は $O(N)$ 個です。

`to(v,k)` は $O(1+\log N)$、`prod(v,k)` は $k$ が入口までの距離以下のとき $O(1+\log N)$ 、それより大きいとき $O(1+\log(k/c+1))$ 回の演算（$c$ はサイクルの長さ）です。区間積は `to` を 1 回挟みます。

## 注意

- 大きな $k$ では積に現れる値の個数も巨大になります。`long long` の和では、値次第で符号付きオーバーフロー（未定義動作）が起こりえます（必ず起こるわけではありません）。`unsigned` 型の加算は数学上の正確な和ではなく $2^w$ を法とする剰余なので、剰余でよい問題にだけ使えます。
- 逆元が計算できない、または高コストなら `FunctionalGraphMonoid` を使ってください。
- ABC241 E（`tests/verify/doubling/abc241_e.test.cpp`）では、`FunctionalGraphMonoid` と結果を突き合わせて検証しています。
