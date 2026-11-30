---
title: kth_root_integer
documentation_of: //Math/kth_root_integer.hpp
---

## 概要

$x^k\le a$ を満たす最大の非負整数 $x$ を、$x$ の上位ビットから確定します。

```cpp
uint64_t kth_root_integer(uint64_t a, int k);
```

$0\le a<2^{64}$、$k\ge1$。$k=1$ なら `a` を返します。$2\le k<64$ では $x<2^{32}$ を使い、累乗前の割り算でオーバーフローを防ぎます。$k\ge64$ では無条件で $1$ を返すため、正しい整数根が必要な場合はこの分岐で $a>0$ が必要です。$a=0$ の正しい根は $0$ です。

時間は $2\le k<64$ で上界 $O(32k)$、その他は $O(1)$ です。追加空間は $O(1)$ です。
