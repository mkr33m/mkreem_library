---
title: MP
documentation_of: //String/MP.hpp
---

## 概要

文字列の各接頭辞に対し、自分自身より短い接頭辞と接尾辞の最長一致長を求めます。失敗表としてパターン検索に使うと、照合が失敗した位置から比較を再開できます。

## 使用例

```cpp
#include "String/MP.hpp"

auto fail = MP("ababa");    // {-1, 0, 0, 1, 2, 3}
int border = fail[5];      // 3。"ababa" の両端にある "aba" の長さ。
```

パターン $P$ を本文 $T$ から探す例です。$P$ が空でないとき、一致が終わる位置 `i` を列挙します。

```cpp
std::string P = "aba", T = "ababa";
auto fail = MP(P);                 // {-1, 0, 0, 1}
int m = (int)P.size(), j = 0;
for (int i = 0; i < (int)T.size(); i++) {
    while (j >= 0 && (j == m || T[i] != P[j])) j = fail[j];
    j++;
    if (j == m) {
        // T[i-m+1, i+1) が P と一致。i = 2, 4。
    }
}
```

## 仕様

```cpp
std::vector<int> MP(std::string S);
```

$n=\lvert S\rvert$ とすると、返り値の長さは $n+1$ です。$i\ge1$ で `res[i]` は $0\le k<i$ かつ $S[0,k)=S[i-k,i)$ を満たす最大の $k$ です。`res[0]` は番兵の $-1$ です。$n+1$ は `int` に収まる必要があります。

時間は $O(n+1)$、返り値と引数のコピーを含む空間は $O(n+1)$ です。
