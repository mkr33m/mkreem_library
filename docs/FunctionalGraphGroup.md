---
title: Functional Graph Group
documentation_of: //Graph/FunctionalGraphGroup.hpp
---

## 概要

逆元が求められるモノイド（群）なら、流入木の入口までの積とサイクルの累積積を保持することで、グラフのジャンプ表とは別の集計表の記憶量を線形に抑えられます。群は非可換でも構いません。

## 使用例

```cpp
#include "Graph/FunctionalGraphGroup.hpp"

constexpr auto add = [](long long a, long long b) { return a + b; };
constexpr auto zero = [] { return 0LL; };
constexpr auto inv = [](long long x) { return -x; };
FunctionalGraphGroup<long long, add, zero, inv> fg({1, 2, 1}, {10, 20, 30});
auto [v, sum] = fg.jump(0, 5); // 1, 110
long long range = fg.prod(0, 2, 4); // 50
```

## 操作

`FunctionalGraphGroup<S,op,e,inv>(P,V)` または `build(P,V)` で構築します。op は結合的、e は双方向単位元、inv は双方向逆元とし、すべての行き先が頂点範囲内であることが必要です。値は既定構築不要です。

`size()`、`graph()`（FunctionalGraph の const 参照）、`to(v,k)`、`prod(v,k)`、`prod(v,l,r)`、`jump(v,k)` を提供します。回数は非負の `uint64_t` です。積は最初の k 頂点、区間版では半開区間 [l,r) の訪問順で、0回は単位元です。

## 計算量

サイクルまでの距離の最大を $D$ とすると、移動用の補助表を含めた構築時間・空間は $O(N(1+\log(D+1)))$、集計値自体の前計算時間・記憶量は $O(N)$ です。流入路は入口までの累積積の右側に逆元を掛け、サイクルの区間は累積積の左側に逆元を掛けます。周回の繰り返しは二分累乗で計算します。

移動クエリは $O(1+\log N)$、積は $O(1+\log N+\log(k+1))$。演算、逆元、値のコピーは定数時間とします。
