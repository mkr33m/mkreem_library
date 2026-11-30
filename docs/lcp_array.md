---
title: lcp_array
documentation_of: //String/lcp_array.hpp
---

## 概要

接尾辞配列の辞書順で隣り合う接尾辞について、最長共通接頭辞（LCP）の長さを求めます。

```cpp
std::vector<int> lcp_array(const std::string& S);
```

$n=|S|$ とし、`sa = suffix_array(S)` とすると、返り値の添字 $i$ は接尾辞 $S[\mathrm{sa}[i],n)$ と $S[\mathrm{sa}[i+1],n)$ の LCP の長さです。$n\le1$ なら空、その他では長さ $n-1$ の配列を返します。文字はバイト単位です。`suffix_array` の整数添字の制約も適用されます。

逆順位を使って、開始位置を一つ進めると LCP が高々 $1$ しか減らないことを利用します。LCP の計算は $O(n)$ 時間ですが、関数全体では接尾辞配列の構築も含めて $O(1+n\log(n+1))$ 時間です。バイトの文字種数を定数とすると、出力を含む追加空間は $O(n+1)$ です。

## 使用例

```cpp
auto lcp = lcp_array("banana"); // {1, 3, 0, 0, 2}
```
