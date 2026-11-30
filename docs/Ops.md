---
title: Ops
documentation_of: //Others/Ops.hpp
---

## 概要

`Matrix<Ops>` に渡す演算と単位元を定義します。各演算は単体でも利用できます。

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
