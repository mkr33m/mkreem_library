---
title: DynamicRollingHash
documentation_of: //String/DynamicRollingHash.hpp
---

長さが変わらない列で、1 文字（1 要素）ずつ書き換えながら区間の一致・回文・LCP・辞書順を調べるときに使います。更新と区間取得はどちらも $O(\log n)$ です。

| 状況 | 使うもの |
| --- | --- |
| 更新なし | `RollingHash`（取得が $O(1)$） |
| 1 点更新のみ、長さ一定 | `DynamicRollingHash` |
| 区間代入・区間反転・挿入・削除がある | `EditableRollingHash` |
| 両端の出し入れと全体のハッシュだけ | `DequeRollingHash` |

## 使用例

```cpp
#include "String/DynamicRollingHash.hpp"
#include "String/RollingHash.hpp"
#include <cassert>

int main() {
    DynamicRollingHash s("abxca");
    assert(!s.is_palindrome(0, 5));        // "abxca" は回文でない
    s.set(3, 'b');                         // "abxba"
    assert(s.is_palindrome(0, 5));
    assert(s.value(1, 4) == RollingHash("bxb").value());
    assert(s.get_reversed(0, 2) == s.get(3, 5));   // "ab" の反転 "ba" は [3,5)
    assert(s.lcp(0, 5, 3, 5) == 0);        // "abxba" と "ba" は先頭が異なる
    assert(s.lcs(0, 5, 3, 5) == 2);        // 共通接尾辞 "ba"
}
```

## 操作早見表

| 操作 | 戻り値・効果 | 時間 |
| --- | --- | --- |
| `DynamicRollingHash(s,ctx)` | 入力列から構築。基数管理用の `ctx` は省略可能 | $O(n+1)$ |
| `size()`、`empty()`、`at(i)` | 長さ、空か、位置 $i$ の値 | $O(1)$ |
| `set(i,x)` | 位置 $i$ を `x` に変更 | $O(\log(n+2))$ |
| `all_hash()`、`value()` | 全体のハッシュ、長さ・基数付きの値 | $O(1)$ |
| `get(l,r)`、`value(l,r)` | 区間のハッシュ、長さ・基数付きの値 | $O(\log(n+2))$ |
| `get_reversed(l,r)`、`get_rev(l,r)` | 元の区間の逆順、反転済みの列における区間 | $O(\log(n+2))$ |
| `is_palindrome(l,r)`、`equal(l,r,s,t)` | 回文判定、二区間の一致判定 | $O(\log(n+2))$ |
| `lcp(l,r,s,t)`、`lcs(l,r,s,t)`、`compare(l,r,s,t)`、`less(l,r,s,t)` | 最長共通接頭辞長・接尾辞長、辞書順の比較結果・小さいか | $O(\log^2(n+2))$ |

## 制約と仕組み

添字は $0 \le i < n$、区間は $0 \le l \le r \le n$ の半開区間です。範囲外は `assert` で検査するだけで、`NDEBUG` では未定義動作です。`prefix(k)`、`suffix(k)`、別の列を第 1 引数に取る比較も `RollingHash` と同じ形で使えます。空区間はハッシュが $0$ で回文です。空列からも構築できます。長さは構築後に変えられず、`push_back` や `insert` はありません。基数の異なる列を比較すると `std::invalid_argument` です。

`DoubleDynamicRollingHash` は二重、`BasicDynamicRollingHash<T,K>` は整数型と本数を指定できます。`char` では `std::string_view`、整数列では `std::vector<T>` を渡します。ハッシュが一致しても衝突の可能性があります。

各葉に順方向は $B^{n-1-i}$、逆方向は $B^i$ の重みを掛け、両方の区間和を一つのセグメント木で管理します。取得時に逆累乗で位置を揃えます。長さを 2 の冪に切り上げず、節点数は $2n$ です。本数 $K$ に対して表の時間は $K$ 倍、空間は共有表を含めて $O(K(n+1))$ です。
