---
title: Bidirectional Doubling
documentation_of: //Algorithm/BidirectionalDoubling.hpp
---

## 概要

遷移関数が置換なら逆置換を構築でき、正方向・逆方向の移動やモノイド積を同じ形式で取得できます。

## 使用例

```cpp
#include "Algorithm/BidirectionalDoubling.hpp"

BidirectionalDoubling<> db({1, 2, 0}, UINT64_MAX);
int u = db.to(0, -1);             // 2
int v = db.to_forward(0, 4);      // 1
int w = db.to_backward(1, 4);     // 0

constexpr auto add = [](int a, int b) { return a + b; };
constexpr auto zero = [] { return 0; };
BidirectionalDoubling<int, add, zero> agg({1, 2, 0}, {10, 20, 30}, 100);
auto [dest, sum] = agg.jump(0, -2); // 1, 40
```

## 構築・操作

`BidirectionalDoubling<S=void,op=nullptr,e=nullptr>(P,max_k)` として置換を渡します。モノイド版では `(P,V,max_k)` で両方向の値を共通に、`(P,A,B,max_k)` で正・逆方向それぞれの出発頂点の値を指定します。置換に -1 や重複は認めません。`max_k` の既定値は通常の Doubling と同じです。

| 操作 | 意味 |
| --- | --- |
| `size()`, `max_k()` | 頂点数、指定上限 |
| `reserve(k)` | 両方向の追加段を構築 |
| `next_vertex(v)`, `prev_vertex(v)` | 直後・直前の頂点 |
| `to_forward(v,k)`, `to_backward(v,k)` | 方向指定の移動 |
| `jump_forward(v,k)`, `jump_backward(v,k)` | 方向指定の移動と積（移動のみ版では移動先） |
| `prod_forward(v,k)`, `prod_backward(v,k)` | 方向指定の訪問順積 |
| `prod_forward(v,l,r)`, `prod_backward(v,l,r)` | 方向指定の半開区間積 |
| `to(v,k)`, `jump(v,k)`, `prod(v,k)` | k の符号で方向を指定 |

積の操作はモノイド版のみです。符号付き API には `int64_t` を渡し、負なら逆方向です（最小値も処理可能）。64 bit 非負全域の回数には方向指定 API の `uint64_t` を使用します。積は移動方向に従った出発頂点の値の畳み込みで、逆方向の値は正方向の積を反転・逆元化したものとは限りません。

## 計算量

正・逆の両表を構築するため、構築時間と空間は $O(N(1+\log(K+1)))$ （K は指定上限）、移動・積は $O(1+\operatorname{popcount}(k))$ です。
