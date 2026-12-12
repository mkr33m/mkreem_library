---
title: DequeRollingHash
documentation_of: //String/DequeRollingHash.hpp
---

両端から要素を出し入れしながら、列全体のハッシュや回文判定を使います。固定長の窓を 1 文字ずつずらす処理に向いています。

## 使用例

```cpp
#include "String/DequeRollingHash.hpp"
#include "String/RollingHash.hpp"
#include <cassert>

int main() {
    DequeRollingHash q("ab");
    q.push_back('a');                  // "aba"
    assert(q.is_palindrome());
    q.pop_front();
    q.push_front('c');                 // "cba"
    assert(q.value() == RollingHash("cba").value());
    assert(q.reversed_hash() == RollingHash::hash_of("abc"));
    q.pop_back();
    assert(q.front() == 'c' && q.back() == 'b');
}
```

## 操作早見表

| 操作 | 戻り値・効果 |
| --- | --- |
| `DequeRollingHash()`、`DequeRollingHash(s,ctx)` | 空列、または入力列から構築。`ctx` は省略可能 |
| `size()`、`empty()` | 要素数、空かどうか |
| `front()`、`back()` | 先頭、末尾の要素を返す |
| `push_front(x)`、`push_back(x)` | 先頭、末尾に 1 要素を追加 |
| `pop_front()`、`pop_back()` | 先頭、末尾を削除。戻り値なし |
| `all_hash()`、`reversed_hash()` | 列全体の順方向、逆方向のハッシュ |
| `value()`、`is_palindrome()` | 長さ・基数付きの値、列全体が回文か |
| `clear()` | 両方向の値を初期化し空にする |

## 制約と計算量

要素の取得・削除は非空の場合に行います。空列のハッシュは $0$、回文判定は真です。区間を指定して取得する場合は `DynamicRollingHash` や `EditableRollingHash` を使います。

`BasicDequeRollingHash<T,K>` は 64 bit 以下の整数型と本数を指定できます。`DoubleDequeRollingHash` は文字列の二重ハッシュです。基数が共通なら `RollingHash` の同じ型・本数の `value()` と比較できます。判定には衝突の可能性があります。

長さ $n$ の入力からの構築は $O(K(n+1))$、`clear` は $O(n+K)$、他の操作は償却 $O(K)$ 以下です。要素を `std::deque` に保持し、順方向・逆方向と $B^n$ を更新します。累乗表の延長は不要で、要素以外の追加領域は $O(K)$ です。
