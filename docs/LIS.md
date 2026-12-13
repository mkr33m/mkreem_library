---
title: LIS
documentation_of: //Algorithm/LIS.cpp
---

## 概要

数列 $A$ の最長増加部分列の**長さ**を返します。部分列そのものは復元できません。

- `LIS(A)`: 狭義単調増加（同じ値は選べない）
- `LIS<T, false>(A)`: 広義単調増加（同じ値を続けて選んでよい）

## 使用例

```cpp
#include "Algorithm/LIS.cpp"

std::vector<int> a{3, 1, 2, 2, 5};
int strict = LIS(a);                    // 3（例: 1, 2, 5）
int nondecreasing = LIS<int, false>(a); // 4（例: 1, 2, 2, 5）

std::vector<int> empty;
int zero = LIS(empty);                  // 0
```

## 仕様

```cpp
template<typename T, bool strict = true>
int LIS(const std::vector<T>& A);
```

- `strict = true`（既定）なら狭義、`false` なら広義の最長単調増加部分列の長さを返します。
- 空列では $0$ を返します。
- $N = \lvert A \rvert$ が `int` に収まる必要があります。
- `T` はコピー・代入でき、`<` が狭義弱順序になっている必要があります。浮動小数点数の NaN は使えません。

時間計算量は $O(N \log N)$、追加空間は $O(N)$ です。

## 注意点

- 拡張子は `.cpp` ですが、関数テンプレートを定義したファイルです。直接コンパイルせず、`#include` して使います。
- 内部では「長さ $k$ の増加部分列の末尾の最小値」を昇順に保持し、各要素を二分探索で置き換えます。狭義は `lower_bound`、広義は `upper_bound` を使います。
