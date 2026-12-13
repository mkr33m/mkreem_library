---
title: MatrixPower
documentation_of: //Math/MatrixPower.hpp
---

同じ正方行列で何度も $A^k v$ を求めるなら、`MatrixPower<Ops>` に二乗のべきを保存します。1 回だけなら `A.pow_vec(k,v)`、累乗和なら `A.pow_sum(k)` が使えます。

## 使用例

```cpp
#include "Math/MatrixPower.hpp"
#include <cassert>

int main() {
    Mat<long long> a = { {1, 1}, {1, 0} };
    MatrixPower<AddMulOps<long long>> p(a, 50);
    assert(p.apply(5, {1, 0})[0] == 8);
    assert(p.pow(10)(0, 0) == 89);
    assert(p.pow(0) == Mat<long long>::identity(2));
}
```

## API

以下では `max_k` を $K$ と書きます。

| 呼び出し | 結果 | 時間 |
| --- | --- | --- |
| `MatrixPower<Ops> p(A,max_k)` | $2^i\leq K$ の範囲で $A^{2^i}$ を保存 | $O(1+N^3\log(K+1))$ |
| `p.pow(k)` | $A^k$ を `Matrix<Ops>` で返す | $O(1+N^2+N^3\log(k+1))$ |
| `p.apply(k,v)` | 長さ $N$ の列ベクトルから $A^kv$ を返す | $O(1+N+N^2\log(k+1))$ |

## 制約

- $A$ は `Matrix<Ops>` の $N\times N$ 行列です（`BinaryMatrix`, `StaticMatrix` は対象外）。`Ops` の条件は [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) と同じ半環です。`apply` に渡すベクトルの長さは $N$ とします。構築後に元の行列を書き換えても表は変わりません。`apply` の結果は `std::vector<Ops::T>` です。どちらの問い合わせも表を変更しません。
- 指数・上限は 64 ビット以下の整数で、$0\leq k\leq K\leq 2^{64}-1$ です。負なら `std::invalid_argument`、上限超過は表のビット数にかかわらず `std::out_of_range` です。上限 0 のとき表は空になり、指数 0 で単位行列または入力ベクトルを返します。
- 空間は $O(1+(1+N^2)\log(K+1))$ です。上限までの二乗で生じるすべての中間値が表現できる必要があります。乗法の交換法則は不要です。
