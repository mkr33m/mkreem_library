---
title: LIS
documentation_of: //Algorithm/LIS.cpp
---

## 概要

部分列を構成する要素の末尾の最小値を長さごとに管理し、最長単調部分列の長さを返します。

```cpp
template<typename T, bool strict = true>
int LIS(const std::vector<T>& A);
```

`strict = true` なら狭義単調増加、`false` なら広義単調増加です。空列では $0$ を返します。$N=|A|$ とし、$N$ が `int` に収まる必要があります。`T` の値はコピー・代入でき、`<` が厳密弱順序を定める必要があります。浮動小数点の NaN は使えません。

時間 $O(N\log(N+1))$、追加空間 $O(N+1)$ です。

## 注意点

拡張子は `.cpp` ですが、関数テンプレートを定義するファイルです。インクルードして使います。
