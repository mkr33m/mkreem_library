---
title: DequeRollingHash
documentation_of: //String/DequeRollingHash.hpp
---

両端から要素を出し入れしながら、列**全体**のハッシュと回文判定を $O(1)$ で得ます。固定長の窓を 1 文字ずつずらす処理や、両端に文字を足して回文かを見る処理に向いています。部分区間は取れないので、その場合は次を選びます。

| 必要な操作 | 使うもの |
| --- | --- |
| 先頭・末尾の出し入れと全体のハッシュ | `DequeRollingHash` |
| 任意の区間のハッシュ、末尾の追加・削除 | `RollingHash` |
| 長さ一定で 1 点の書き換えと区間取得 | `DynamicRollingHash` |
| 途中の挿入・削除・反転と区間取得 | `EditableRollingHash` |

## 使用例

```cpp
#include "String/DequeRollingHash.hpp"
#include "String/RollingHash.hpp"
#include <cassert>
#include <string>
#include <vector>

int main() {
    DequeRollingHash q("ab");
    q.push_back('a');                  // "aba"
    assert(q.is_palindrome());
    q.pop_front();
    q.push_front('c');                 // "cba"
    assert(q.value() == RollingHash("cba").value());
    assert(q.reversed_hash() == RollingHash::hash_of("abc"));
    q.pop_back();                      // "cb"
    assert(q.front() == 'c' && q.back() == 'b');

    // 長さ 2 の窓をずらして "ab" の出現位置を集める。
    const std::string s = "abxab";
    const auto target = RollingHash("ab").value();
    DequeRollingHash window;
    std::vector<int> positions;
    for (int i = 0; i < static_cast<int>(s.size()); ++i) {
        window.push_back(s[i]);
        if (window.size() > 2) window.pop_front();
        if (window.size() == 2 && window.value() == target) positions.push_back(i - 1);
    }
    assert(positions == std::vector<int>({0, 3}));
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
| `context()`、`base()` | 基数・累乗表を管理する `RollingHashContext`、基数 |
| `clear()` | 両方向の値を初期化し空にする |

## 制約と計算量

`front`、`back`、`pop_front`、`pop_back` は非空のときだけ呼べます。空の場合は `assert` で検査するだけで、`NDEBUG` では未定義動作です。空列のハッシュは $0$、回文判定は真です。長さが `INT_MAX` を超える追加は `std::length_error` を投げます。

`BasicDequeRollingHash<T,K>` は 64 bit 以下の整数型と本数を指定できます。`DoubleDequeRollingHash` は文字列の二重ハッシュです。`RollingHash` の同じ型・本数の `value()` と、基数が共通なら比較できます。基数が異なると例外ではなく不一致になります。長さが違う場合も `value()` なら不一致です。生の `all_hash()` どうしを比べる場合は長さを別に確認してください。判定には衝突の可能性があります。

長さ $n$ の入力からの構築は $O(K(n+1))$、`clear` は $O(n+K)$、他の操作は償却 $O(K)$ 以下です。要素を `std::deque` に保持し、順方向・逆方向と $B^n$ を更新します。累乗表の延長は不要で、要素以外の追加領域は $O(K)$ です。
