---
title: Ops
documentation_of: //Others/Ops.hpp
---

[Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) の加法と乗法を選びます。経路の最小コストには `MinPlusOps`、到達可能性には `BoolOps`、偶奇には `XorAndOps<bool>` が使えます。

## 使用例

```cpp
#include "Others/Ops.hpp"
#include "Math/Matrix.hpp"
#include <cassert>

int main() {
    Matrix<MinPlusOps> a(3, 3);
    a(0, 1) = 2;
    a(1, 2) = 3;
    a(0, 2) = 9;
    auto best = a.pow_sum(3);  // 辺を 0, 1, 2 本使う経路
    assert(best(0, 2) == 5 && best(2, 0) == MinPlusOps::zero());
    assert(best(0, 0) == 0);
    assert(XorAndOps<unsigned>::one() == static_cast<unsigned>(-1));
}
```

辺数ちょうど $K$ 本なら `pow(K)`、高々 $K$ 本なら `pow_sum(K+1)` です。$K+1$ を表現できる型を使ってください。

## 演算の早見表

すべて `T` を要素型とし、静的関数 `add(a,b)`, `mul(a,b)`, `zero()`, `one()` は `T` を返します。

| 型 | 加法 | 乗法 | 加法単位元 | 乗法単位元 |
| --- | --- | --- | --- | --- |
| `AddMulOps<T>` | 加算 | 乗算 | 0 | 1 |
| `MinPlusOps` | min | 加算 | `LLINF` | 0 |
| `MaxPlusOps<T>` | max | 加算 | 下記の負の番兵 | 0 |
| `BoolOps` | 論理 OR | 論理 AND | 偽 | 真 |
| `XorAndOps<T>` | XOR | AND | 全ビット 0 | 全ビット 1 |
| `OrAndOps<T>` | OR | AND | 全ビット 0 | 全ビット 1 |
| `MinMaxOps<T>` | min | max | `max()` | `lowest()` |
| `MaxMinOps<T>` | max | min | `lowest()` | `max()` |

## 制約と注意点

- 加法は可換モノイド、乗法はモノイドで、乗法は加法に左右から分配され、加法単位元を両側の吸収元とします。乗法の交換法則は不要です。`AddMulOps` と `XorAndOps` は `sub` も持ちます。逆元を使う処理は体に限ります。
- `MinPlusOps` の型は `long long` で、有限値は型の下限以上かつ `LLINF` 未満です。`MaxPlusOps<T>` は指定した符号付きの型を使います。既定の `long long` では `-LLINF`、他の符号付き整数では型の最小値、浮動小数点では負の無限大が番兵です。有限値は番兵より大きく、型の範囲内とします。従来の `MaxPlusOps<int>` で 64 ビットが必要な場合は `MaxPlusOps<long long>` を明示してください。
- 番兵を含む積は番兵です。有限値同士は中間和もすべて範囲内である必要があります。型のオーバーフローや番兵との衝突を検出した積は `std::overflow_error` を投げます。飽和させると結合順で結果が変わるためです。通常の `AddMulOps` のオーバーフローは検査しません。
- ビット演算には `bool`、符号なし整数、`std::bitset` などを使えます。`XorAndOps<>` は `bool` を使う $\mathbb{F}_2$ です。複数ビットでは全ビットが 1 の値が乗法単位元で、一般に体にはなりません。min/max は `std::numeric_limits<T>` の有限範囲を使います。
- 固定幅の数値では表の演算は $O(1)$ です。ビット集合の演算は格納ワード数に比例します。
