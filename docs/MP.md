---
title: MP
documentation_of: //String/MP.hpp
---

## 概要

Morris–Pratt 法の失敗表を計算します。各接頭辞について、その接頭辞自身より短い接頭辞と接尾辞の最長一致を記録します。

```cpp
std::vector<int> MP(std::string S);
```

$n=|S|$ とすると、返り値の長さは $n+1$ です。$i\ge1$ で `res[i]` は $0\le k<i$ かつ $S[0,k)=S[i-k,i)$ を満たす最大の $k$ です。`res[0]` は番兵の $-1$ です。$n+1$ は `int` に収まる必要があります。

時間は $O(n+1)$、返り値と引数のコピーを含む空間は $O(n+1)$ です。

## 使用例

```cpp
auto failure = MP("ababa"); // {-1, 0, 0, 1, 2, 3}
```
