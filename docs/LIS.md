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

`strict = true` なら狭義単調増加、`false` なら広義単調増加です。空列では $0$ を返します。$N=|A|$ とし、$N+1$ が `int` に収まる必要があります。`T` は `std::numeric_limits<T>` が利用でき、比較順で全要素が `lowest()` と `max()` の間に厳密に入る型とします。浮動小数点の NaN は使えません。

時間 $O(N\log(N+1))$、追加空間 $O(N+1)$ です。

## 注意点

拡張子は `.cpp` ですが、関数テンプレートを定義するファイルです。`<algorithm>`、`<limits>`、`Others/macros.hpp` を先にインクルードしてください。番兵の値を入力すると、長さの過小計算や範囲外アクセスが起きる場合があります。
