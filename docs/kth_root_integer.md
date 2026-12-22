---
title: kth_root_integer
documentation_of: //Math/kth_root_integer.hpp
---

## 概要

$a$ の $k$ 乗根を整数で厳密に求めます。切り捨てには `kth_root_integer`、切り上げには `kth_root_integer_ceil` を使います。浮動小数点の誤差は整数での補正で取り除かれるので、$a$ は `uint64_t` の全範囲を使えます。

## 使用例

```cpp
#include <cassert>
#include <cstdint>
#include <cstdio>
#include "Math/kth_root_integer.hpp"

int main() {
    assert(kth_root_integer(80, 3) == 4);       // 4^3 <= 80 < 5^3
    assert(kth_root_integer_ceil(80, 3) == 5);  // 4^3 < 80 <= 5^3
    assert(kth_root_integer_ceil(64, 3) == 4);  // 割り切れるなら一致
    assert(kth_root_integer(UINT64_MAX, 2) == 4294967295ULL);
    assert(kth_root_integer(UINT64_MAX, 3) == 2642245);
    assert(kth_root_integer(UINT64_MAX, 64) == 1);

    std::printf("%llu\n", (unsigned long long)kth_root_integer_ceil(UINT64_MAX, 2));
    std::printf("%llu\n", (unsigned long long)kth_root_integer(UINT64_MAX, 3));
}
```

出力は次のとおりです。

```
4294967296
2642245
```

## 仕様

```cpp
uint64_t kth_root_integer(uint64_t a, int k);
uint64_t kth_root_integer_ceil(uint64_t a, int k);
```

- `kth_root_integer(a, k)` は $x^k\le a$ を満たす最大の非負整数 $x$ を返します。
- `kth_root_integer_ceil(a, k)` は $x^k\ge a$ を満たす最小の非負整数 $x$ を返します。
- $a$ は $0$ から $2^{64}-1$ まで、$k$ は 1 以上の `int` です。$k<1$ は `assert` に失敗します。
- $a=0$ なら、どの $k$ でも切り捨て・切り上げとも $0$ です。$a=1$ なら、どちらも $1$ です。
- $k=1$ なら切り捨ては $a$ そのもの、切り上げも $a$ です。
- $k\ge64$ なら、切り捨ては $a=0$ で $0$、$a>0$ で $1$ です。`INT_MAX` のような大きい $k$ も使えます。
- $a=2^{64}-1$ の切り上げは、$k=1$ で $2^{64}-1$、$k=2$ で $2^{32}$、$k\ge64$ で $2$ です。結果は `uint64_t` に収まります。
- 時間も追加空間も $O(1)$ です。

どちらも `Math/kth_root_integer.hpp` を読み込めばグローバル名で使えます。`Math/math.hpp` を読み込めば `math::kth_root_integer`、`math::kth_root_integer_ceil` としても使えます。

## アルゴリズム

### 切り捨て

$k$ に応じて方法を切り替えます。

- $k=1$ は $a$ をそのまま返します。
- $k=2$ は `double` の平方根で近似し、差を整数で 1 だけ補正します。
- $a<2^k$ なら答えは $0$ か $1$ なので、$a\ne0$ かどうかを返します。$k\ge64$ もここに含まれます。
- $3\le k\le8$ は近似値から始めます。$k=4,8$ は平方根を重ねます。$k=3,5,6,7$ は $a$ の上位ビットで表を引き、Taylor 展開の多項式で評価します。その後、答えの上限（$k=3$ で $2642245$、$k=8$ で $255$ など）を超えない範囲で、$x^k\le a<(x+1)^k$ になるまで $x$ を 1 ずつ動かします。累乗は答えの上限以下の候補にしか使わないので、64 bit を超えません。
- $9\le k\le63$ は答えが小さい（$k\ge32$ なら $3$ 以下など）ので、$x^k-1$ の表を持ち、答えを上位ビットから二分探索で決めます。表は $2^{64}-1$ で飽和させるため、$a=2^{64}-1$ でも比較 1 回で判定できます。

### 切り上げ

$a>0$ のとき、整数 $x$ について $x^k\ge a$ と $x^k>a-1$ は同値です。よって

$$\text{ceil}(a,k)=\text{floor}(a-1,k)+1$$

で求まります。$a=0$ は $0$ を返します。$a-1<2^{64}$ なので、$a=2^{64}-1$ でも桁あふれしません。
