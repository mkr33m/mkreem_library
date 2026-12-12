---
title: Functional Graph Monoid
documentation_of: //Graph/FunctionalGraphMonoid.hpp
---

## 概要

関数グラフ上のモノイド積を、サイクルまでの流入路・サイクルの整数周回・余りへ分割して取得します。64 bit 全域の移動回数に対応しながら、前計算の段数は頂点数で抑えられます。

## 使用例

```cpp
#include "Graph/FunctionalGraphMonoid.hpp"

constexpr auto add = [](unsigned long long a, unsigned long long b) { return a + b; };
constexpr auto zero = [] { return 0ULL; };
FunctionalGraphMonoid<unsigned long long, add, zero> fg({1, 2, 1}, {10, 20, 30});
auto [v, sum] = fg.jump(0, 5); // 1, 110
auto part = fg.prod(0, 1, 3); // 50
```

## 操作

`FunctionalGraphMonoid<S,op,e>(P,V)` または `build(P,V)` で構築します。全頂点の行き先は有効な頂点であること、配列の長さが同じこと、演算が結合的で単位元を持つことが必要です。非可換演算にも対応します。演算・値のコピーを定数時間とします。

| 操作 | 内容 |
| --- | --- |
| `size()` | 頂点数 |
| `graph()` | FunctionalGraph への const 参照（分解や距離問い合わせ） |
| `to(v,k)` | k 回移動した先 |
| `prod(v,k)` | k 頂点の訪問順積 |
| `prod(v,l,r)` | 訪問経路上の半開区間 [l,r) の積 |
| `jump(v,k)` | 移動先と区間積の pair |

回数は非負の `uint64_t` を使用し、0回の積は単位元です。全区間の積が有効な型・演算を使用してください。サイクル上でも毎回始点に応じた周回積を用いるため、非可換演算の順序は保持されます。

## 計算量

構築時間・空間は $O(N(1+\log N))$、移動は $O(1+\log N)$、積は $O(1+\log N+\log(k+1))$。大きな k に対して頂点ごとの64段の集計表は不要です。
