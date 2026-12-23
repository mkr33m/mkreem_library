---
title: Manacher
documentation_of: //String/Manacher.hpp
---

## 概要

文字列（または列）のすべての中心について、最長の回文の半径を $O(n)$ で求めます。次のような用途に使えます。

- 部分列 $[l, r)$ が回文かの判定を $O(1)$ で行う（`is_palindrome`）。
- 最長回文部分文字列（`longest`）、回文部分文字列の個数（`count`）。
- Library Checker の Enumerate Palindromes のように、中心ごとの最長回文の長さを並べた列を得る（`manacher`, `lengths`）。
- 中心ごとの半径を直接使う（`odd`, `even`）。回文分解の DP などで使います。

添字は 0-indexed、区間は半開区間 $[l, r)$ です。要素は `==` で比べられれば何でもよく、`std::string`、`std::vector<int>` などが使えます。

## 使用例

```cpp
#include <cassert>
#include <string>
#include <utility>
#include <vector>
#include "String/Manacher.hpp"

int main() {
    // Enumerate Palindromes 形式: 長さ 2n-1 で、偶数番目は文字、奇数番目は文字の間が中心
    assert((manacher("abba") == std::vector<int>{1, 0, 1, 4, 1, 0, 1}));

    std::string s = "abaaba";
    Manacher m(s);
    assert(m.is_palindrome(1, 5));    // "baab"
    assert(!m.is_palindrome(0, 2));   // "ab"
    assert(m.is_palindrome(2, 2));    // 空列は回文
    assert((m.longest() == std::pair<int, int>{0, 6}));  // [0, 6) = "abaaba"
    assert(m.count() == 11);          // a b a a b a, aba x2, aa, baab, abaaba
    assert((m.lengths() == std::vector<int>{1, 0, 3, 0, 1, 6, 1, 0, 3, 0, 1}));

    // 中心ごとの半径
    assert((m.odd == std::vector<int>{1, 2, 1, 1, 2, 1}));        // odd[1] = 2: "aba"
    assert((m.even == std::vector<int>{0, 0, 0, 3, 0, 0, 0}));    // even[3] = 3: "abaaba"

    // 整数列も使える。build で作り直せる
    m.build(std::vector<int>{3, 1, 3});
    assert(m.is_palindrome(0, 3));
}
```

## 操作表

`n` は列の長さです。

| 操作 | 返り値 | 内容 | 時間 |
| --- | --- | --- | --- |
| `Manacher()` | | 空の列として初期化 | $O(1)$ |
| `Manacher(s)`, `build(s)` | | `s` から構築。`build` は作り直す | $O(n)$ |
| `size()` | `int` | 列の長さ $n$ | $O(1)$ |
| `is_palindrome(l, r)` | `bool` | $[l, r)$ が回文か。$0 \le l \le r \le n$。空区間は `true` | $O(1)$ |
| `count()` | `long long` | 回文である空でない区間 $[l, r)$ の個数（出現位置ごとに数える） | $O(n)$ |
| `longest()` | `std::pair<int, int>` | 最長の回文の $[l, r)$。同じ長さなら最も左。空列では $(0, 0)$ | $O(n)$ |
| `lengths()` | `std::vector<int>` | 中心ごとの最長回文の長さ。長さ $2n-1$（空列なら 0） | $O(n)$ |
| `manacher(s)` | `std::vector<int>` | `Manacher(s).lengths()` と同じ | $O(n)$ |
| `odd`, `even` | `std::vector<int>` | 下の表のとおり | |

### odd と even

| メンバ | 大きさ | 意味 |
| --- | --- | --- |
| `odd[i]` | $n$ | 文字 $i$ を中心とする奇数長の回文の最大の半径。長さは $2 \cdot \mathrm{odd}[i] - 1$ で、区間は $[i - \mathrm{odd}[i] + 1,\ i + \mathrm{odd}[i])$。$n \ge 1$ なら $\mathrm{odd}[i] \ge 1$ |
| `even[i]` | $n + 1$ | 文字 $i-1$ と $i$ の間を中心とする偶数長の回文の最大の半径。長さは $2 \cdot \mathrm{even}[i]$ で、区間は $[i - \mathrm{even}[i],\ i + \mathrm{even}[i])$。`even[0]` と `even[n]` は $0$ |

`even` だけ大きさが $n + 1$ なので注意してください（末尾の `even[n]` は常に $0$ です）。空の列では `odd` は空、`even` は要素 1 個（$0$）です。

### lengths の並び

`lengths()` の要素 `a` は、`a[2*i]` が文字 $i$ を中心とする最長の奇数長回文の長さ（$2 \cdot \mathrm{odd}[i] - 1$）、`a[2*i-1]` が文字 $i-1$ と $i$ の間を中心とする最長の偶数長回文の長さ（$2 \cdot \mathrm{even}[i]$、無ければ $0$）です。`"abba"` なら `{1, 0, 1, 4, 1, 0, 1}` です。

## 入力の要件

- 引数は `std::string`、`std::string_view`、`std::vector<T>`、文字列リテラルなど、`size()` と `[]` が使えるものです。`char` の配列とリテラルは、最初の `'\0'` までを対象にします。`'\0'` を含む文字列は `std::string` で渡してください。
- 長さが `INT_MAX` 以上のときは `std::length_error` を投げます。
- `is_palindrome` の範囲外の引数は `assert` で止まります（`NDEBUG` では未定義動作です）。

## 計算量

構築は時間・メモリともに $O(n)$ です。`is_palindrome` は $O(1)$ で、回文判定をハッシュなしで正確に行えます。`count` は最大 $n(n+1)/2$（すべて同じ文字のとき）になるので `long long` です。
