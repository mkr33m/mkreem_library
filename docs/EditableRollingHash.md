---
title: EditableRollingHash
documentation_of: //String/EditableRollingHash.hpp
---

途中への挿入、区間削除、区間反転、同じ値の一括代入を行いながら、任意の部分列のハッシュ・回文・LCP・辞書順を調べます。長さは操作に応じて変わります。計算量は操作によって異なります。1 点操作と基本の区間操作（削除・反転・代入・ハッシュ取得）は期待償却 $O(\log(n+2))$、LCP・LCS・比較は期待 $O(\log^2(n+2))$、長さ $m$ の列の挿入は $m$ にも依存し、`size`、`all_hash` は $O(1)$ です。詳しくは「制約と計算量」を参照してください。

| 更新の種類 | 使うもの |
| --- | --- |
| 1 点の書き換えだけ（長さ一定） | `DynamicRollingHash` |
| 挿入・削除・区間反転・区間代入 | `EditableRollingHash` |
| 末尾の追加・削除だけ | `RollingHash` |
| 両端の出し入れと全体のハッシュだけ | `DequeRollingHash` |

列の内容を一括で取り出す操作はありません。必要なら `at(i)` を 1 要素ずつ呼びます（各期待償却 $O(\log(n+2))$）。ハッシュどうしの比較には `value()` と `value(l,r)` を使います。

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
    assert(s.size() == 4 && s.at(1) == 'x');
    s.erase(1, 1);                      // 空区間は何もしない
    assert(s.size() == 4);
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

区間は操作直前の列で $0 \le l \le r \le n$ の半開区間とします。空区間に対する更新は何もしません。`at`、`set` は $0 \le i < n$、`insert` は $0 \le i \le n$ です。範囲外は `assert` で検査するだけで、`NDEBUG` では未定義動作です。長さが `INT_MAX` を超える挿入は `std::length_error` を投げます。基数の異なる列を比較すると `std::invalid_argument` です。節点の優先度は乱数で決まりますが、ハッシュ値は優先度に依存しません。`BasicEditableRollingHash<T,K>` で整数列や多重ハッシュを扱えます。`DoubleEditableRollingHash` は文字列の二重ハッシュです。衝突の可能性があります。

基本の区間操作（`erase`、`reverse`、`assign`、`get`、`value`、`get_reversed`、`is_palindrome`、`equal`）と 1 点操作（`at`、`set`、1 要素の `insert`）は対数時間、比較系（`lcp`、`lcs`、`compare`、`less`）は対数の 2 乗、列の挿入は挿入長 $m$ に比例する項を含みます。以下は本数 $K$ を固定した場合です。

本数を固定したとき、初期構築は $O(n+1)$、長さ $m$ の挿入は期待償却 $O(m+\log(n+2))$ です。長さ・全体取得は $O(1)$、区間更新・取得と 1 点操作は期待償却 $O(\log(n+2))$、LCP・LCS・辞書順比較は期待 $O(\log^2(n+2))$ です。`reserve` は予約量に対して線形、`clear` は償却 $O(1)$ です。

Implicit Treap の部分木に長さと両方向のハッシュを持ち、反転と代入を遅延伝播します。値 $x$ を $m$ 個並べたハッシュは符号化後の値に $(B^m-1)/(B-1)$ を掛けて求めます。削除時は部分木の根だけを記録し、次の挿入で節点を順次再利用します。最大長と予約量の大きい方を $M$ とすると節点用の空間は $O(K(M+1))$ です。
