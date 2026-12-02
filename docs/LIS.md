---
title: LIS
documentation_of: //Algorithm/LIS.cpp
---

## 概要

数列の最長増加部分列の**長さ**を返します。同じ値を続けて選んでよい場合は、`LIS<T, false>` で最長の広義単調増加部分列の長さを求めます。

## 使用例

```cpp
#include "Algorithm/LIS.cpp"

std::vector<int> a{3, 1, 2, 2, 5};
int strict = LIS(a);              // 3。例は 1, 2, 5。
int nondecreasing = LIS<int, false>(a);  // 4。例は 1, 2, 2, 5。
```

## 仕様

```cpp
template<typename T, bool strict = true>
int LIS(const std::vector<T>& A);
```

`strict = true` なら狭義単調増加、`false` なら広義単調増加です。空列では $0$ を返します。$N=\lvert A\rvert$ とし、$N$ が `int` に収まる必要があります。`T` の値はコピー・代入でき、`<` が厳密弱順序を定める必要があります。浮動小数点の NaN は使えません。

時間 $O(N\log(N+1))$、追加空間 $O(N+1)$ です。

## 注意点

拡張子は `.cpp` ですが、関数テンプレートを定義するファイルです。インクルードして使います。
