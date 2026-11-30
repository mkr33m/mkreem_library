---
title: Ops
documentation_of: //Others/Ops.hpp
---

## 概要

`Matrix<Ops>` に渡す演算と単位元を定義します。現在のインクルード順に依存するため、使うときは `Math/Matrix.hpp` を先にインクルードしてください。`Others/Ops.hpp` を先に読むと、行列側から未宣言の `AddMulOps` が参照されます。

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

数学的な min-plus と max-plus の加法単位元はそれぞれ $+\infty$ と $-\infty$ で、乗法の吸収元でもあります。実装の有限番兵に対する `mul` は普通の加算です。例えば min-plus では負値を足すと到達不能の番兵より小さくなり、max-plus では正値を足すと到達不能の番兵より大きくなります。演算結果が `long long` に収まることに加え、番兵を含める計算で抽象的な半環の法則が成立するとは仮定できません。
