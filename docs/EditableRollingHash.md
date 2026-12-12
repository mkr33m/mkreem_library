---
title: EditableRollingHash
documentation_of: //String/EditableRollingHash.hpp
---

途中への挿入、区間削除、区間反転、同じ値の一括代入をしながら、部分列のハッシュを取得できます。長さが一定で更新が 1 点だけなら `DynamicRollingHash` も使えます。

## 使用例

```cpp
#include "String/EditableRollingHash.hpp"
#include "String/RollingHash.hpp"
#include <cassert>

int main() {
    EditableRollingHash s("abcd");
    s.insert(2, "XY");                  // "abXYcd"
    s.reverse(1, 5);                    // "acYXbd"
    s.erase(2, 4);                      // "acbd"
    s.assign(1, 3, 'x');                // "axxd"
    s.set(3, 'a');                      // "axxa"
    assert(s.is_palindrome(0, 4));
    assert(s.value() == RollingHash("axxa").value());
}
```

## 操作早見表

| 操作 | 戻り値・効果 |
| --- | --- |
| `EditableRollingHash()`、`EditableRollingHash(s,ctx)` | 空列、または入力列から構築。`ctx` は省略可能 |
| `size()`、`empty()`、`at(i)` | 現在の長さ、空か、位置 $i$ の値 |
| `insert(i,x)`、`insert(i,s)` | 位置 $i$ の直前に 1 要素、または列を挿入。$i=n$ なら末尾 |
| `erase(l,r)`、`reverse(l,r)` | 区間を削除、または反転 |
| `set(i,x)`、`assign(l,r,x)` | 1 点、または区間内のすべてを `x` に変更 |
| `all_hash()`、`value()` | 全体のハッシュ、長さ・基数付きの値 |
| `get(l,r)`、`value(l,r)` | 区間のハッシュ、長さ・基数付きの値 |
| `get_reversed(l,r)`、`get_rev(l,r)` | 元の区間の逆順、反転後の列における区間 |
| `is_palindrome(l,r)`、`equal(l,r,s,t)` | 回文判定、二区間の一致判定 |
| `lcp(l,r,s,t)`、`lcs(l,r,s,t)`、`compare(l,r,s,t)`、`less(l,r,s,t)` | 最長共通接頭辞長・接尾辞長、辞書順の比較結果・小さいか |
| `reserve(n)`、`clear()` | 節点と累乗の領域を用意、または空列に戻す |

## 制約と計算量

区間は操作直前の列で $0 \le l \le r \le n$ とします。空区間に対する更新は何もしません。`at`、`set` は $0 \le i < n$、`insert` は $0 \le i \le n$ です。`BasicEditableRollingHash<T,K>` で整数列や多重ハッシュを扱えます。`DoubleEditableRollingHash` は文字列の二重ハッシュです。衝突の可能性があります。

本数を固定したとき、初期構築は $O(n+1)$、長さ $m$ の挿入は期待償却 $O(m+\log(n+2))$ です。長さ・全体取得は $O(1)$、区間更新・取得と 1 点操作は期待償却 $O(\log(n+2))$、LCP・LCS・辞書順比較は期待 $O(\log^2(n+2))$ です。`reserve` は予約量に対して線形、`clear` は償却 $O(1)$ です。

Implicit Treap の部分木に長さと両方向のハッシュを持ち、反転と代入を遅延伝播します。値 $x$ を $m$ 個並べたハッシュは符号化後の値に $(B^m-1)/(B-1)$ を掛けて求めます。削除時は部分木の根だけを記録し、次の挿入で節点を順次再利用します。最大長と予約量の大きい方を $M$ とすると節点用の空間は $O(K(M+1))$ です。
