---
title: Ops
documentation_of: //Others/Ops.hpp
---

## 概要

`Matrix` に渡す演算を選びます。普通の行列積には `AddMulOps`、辺数を固定した最小・最大コストにはそれぞれ `MinPlusOps`、`MaxPlusOps` を使えます。

## 使用例

```cpp
#include "Math/Matrix.hpp"
#include "Others/Ops.hpp"

Matrix<MinPlusOps> cost(3, 3);
cost.set(0, 1, 2);
cost.set(1, 2, 3);
auto two_steps = cost ^ 2;
auto best = two_steps.get(0, 2);    // 5。辺をちょうど 2 本使う最小コスト。
auto missing = two_steps.get(2, 0); // MinPlusOps::zero()。到達不能。
```

## API

```cpp
template <typename S>
struct AddMulOps {
    using T = S;
    static T add(T a, T b);
    static T mul(T a, T b);
    static T zero();
    static T one();
};

struct MinPlusOps {
    using T = long long;
    static T add(T a, T b);
    static T mul(T a, T b);
    static T zero();
    static T one();
};

template <typename S>
struct MaxPlusOps {
    using T = long long;
    static T add(T a, T b);
    static T mul(T a, T b);
    static T zero();
    static T one();
};
```

| 型 | `add(a, b)` | `mul(a, b)` | `zero()` | `one()` |
| --- | --- | --- | --- | --- |
| `AddMulOps<S>` | $a+b$ | $ab$ | `T(0)` | `T(1)` |
| `MinPlusOps` | $\min(a,b)$ | $a+b$ | `LLINF` | $0$ |
| `MaxPlusOps<S>` | $\max(a,b)$ | $a+b$ | `-LLINF` | $0$ |

`MaxPlusOps` はテンプレート引数を取りますが、要素型は `long long` に固定されています。各演算の時間は `long long` または定数時間で算術できる `S` に対し $O(1)$ です。

## 注意点

min-plus では `LLINF` が $+\infty$、max-plus では `-LLINF` が $-\infty$ を表します。どちらも `mul` の一方が番兵なら番兵を返します。有限値と有限値同士の和は min-plus なら `LLINF` 未満、max-plus なら `-LLINF` より大きく、`long long` に収まる必要があります。
