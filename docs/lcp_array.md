---
title: lcp_array
documentation_of: //String/lcp_array.hpp
---

## 概要

辞書順に並べた接尾辞どうしについて、隣り合う組の先頭が何文字一致するかを返します。`lcp[i]` は接尾辞配列の第 `i` 項と第 `i+1` 項に対応します。

## 使用例

```cpp
#include "String/lcp_array.hpp"

auto sa = suffix_array("banana");  // {5, 3, 1, 0, 4, 2}
auto lcp = lcp_array("banana");    // {1, 3, 0, 0, 2}
int common = lcp[1];              // 3。"ana" と "anana" の共通部分。
```

## 仕様

```cpp
std::vector<int> lcp_array(const std::string& S);
```

$n=\lvert S\rvert$ とし、`sa = suffix_array(S)` とすると、返り値の添字 $i$ は接尾辞 $S[\mathrm{sa}[i],n)$ と $S[\mathrm{sa}[i+1],n)$ の LCP の長さです。$n\le1$ なら空、その他では長さ $n-1$ の配列を返します。文字はバイト単位です。`suffix_array` の整数添字の制約も適用されます。

逆順位を使って、開始位置を一つ進めると LCP が高々 $1$ しか減らないことを利用します。LCP の計算は $O(n)$ 時間ですが、関数全体では接尾辞配列の構築も含めて $O(1+n\log(n+1))$ 時間です。バイトの文字種数を定数とすると、出力を含む追加空間は $O(n+1)$ です。
