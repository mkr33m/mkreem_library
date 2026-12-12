---
title: fibonacci_search
documentation_of: //Algorithm/fibonacci_search.hpp
---

## 概要

整数の半開区間で単峰関数を最小化します。評価済みの点を使い回すため、問い合わせ回数に制限がある場合に向いています。最大化は `fibonacci_search<false>` です。

## 使用例

```cpp
#include "Algorithm/fibonacci_search.hpp"
#include <cassert>

int main() {
    int calls = 0;
    auto [x, y] = fibonacci_search(0LL, 101LL, [&](long long t) {
        ++calls;
        return (t - 37) * (t - 37) + 5;
    });
    assert(x == 37 && y == 5 && calls <= 11);
}
```

## 引数と返り値

`fibonacci_search(l, r, f, tie = SearchTie::Left, comp = std::less<>{})` は $[l,r)$ で最適な位置と評価値を `std::pair` で返します。`SearchTie::Right` を指定すると、最適値が並ぶ場合に右端を返します。端点は変更しません。

- `f` は最適区間以外で狭義単調な単峰関数、`comp` は評価値の小さい順を定める比較関数です。[共通仕様](detail/unimodal.hpp.html) も参照してください。
- $l<r$ が必要です。空区間や逆順では `std::invalid_argument` を送出します。仮想的な余白や、既に評価した位置で `f` を呼びません。

## 計算量と仕組み

$N=r-l$ とし、連続するフィボナッチ数 $q,p$ を $p\le N<p+q$ となるまで増やします。先頭から $q$ 番目と $p$ 番目を比較し、勝った点を残して $(p-q,q)$ に戻します。右の候補が区間外なら左を残します。比較ごとの新規評価は最大 1 回で、全体で $O(1+\log N)$ 回、追加空間は $O(1)$ です。

差は符号なし整数で扱い、次のフィボナッチ数が $N$ を超える判定でも和を作りません。符号付き整数型の最小値と最大値を端点に指定できます。
