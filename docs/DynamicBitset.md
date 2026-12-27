---
title: DynamicBitset
documentation_of: //DataStructure/DynamicBitset.hpp
---

## 概要

長さを実行時に決められるビット列です。64 ビットの語にまとめて持つので、全体を扱う操作は $O(n/64)$ です。点と区間のビット操作、個数の数え上げ、次・前の立っているビットの検索、ビット演算、シフトができます。

部分和 DP のように「ある値が作れるか」を並べて持ち、`dp |= dp << w` を繰り返す問題には、`shift_or(w)` を使います。`dp |= dp << w` は一時オブジェクトを作りますが、`shift_or(w)` は追加の領域 $O(1)$ で同じ結果を得ます。`std::bitset` は長さがコンパイル時に決まりますが、`DynamicBitset` は長さを実行時に決められ、区間操作と `find_prev` も使えます。

`#include "DataStructure/DynamicBitset.hpp"` で使えます（C++17 以上）。ビット数の数え上げに `__builtin_popcountll` などを使うので、GCC または Clang が必要です。添字は `int` で、0 が最下位です。

## 使用例

それぞれ `main` を含む独立したプログラムです。出力はコメントに示します。

### 部分和 DP と検索

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/DynamicBitset.hpp"

int main() {
    const std::vector<int> w = {3, 5, 7};
    DynamicBitset dp(15 + 1);          // 0 以上 15 以下の和を表す
    dp.set(0);                         // 何も選ばない和 0
    for (int x : w) dp.shift_or(x);    // dp |= dp << x
    std::cout << dp.count() << ' ' << dp.find_last() << '\n';          // 8 15
    std::cout << dp.find_next(8) << ' ' << dp.find_prev(8) << '\n';    // 10 7
    std::cout << dp.find_next(15) << ' ' << dp.find_prev(0) << '\n';   // -1 -1
    for (int i = dp.find_first(); i != -1; i = dp.find_next(i)) std::cout << i << ' ';
    std::cout << '\n';                                                 // 0 3 5 7 8 10 12 15
}
```

作れる和は 0、3、5、7、8、10、12、15 の 8 通りです。`find_next(8)` は 8 より大きい最小の立っているビット、`find_prev(8)` は 8 より小さい最大のものです。どちらも、見つからなければ -1 を返します。

### 点と区間の操作

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "DataStructure/DynamicBitset.hpp"

std::string str(const DynamicBitset& x) {
    std::string s;
    for (int i = 0; i < x.size(); ++i) s += x[i] ? '1' : '0';
    return s;
}

int main() {
    DynamicBitset b(10);
    b.set(2, 6);                  // 区間 [2, 6) を 1 にする
    b.set(8).set(9, true);        // 点 8 を 1 に、点 9 を bool の値 true にする
    b.reset(3);                   // 点 3 を 0 にする
    b.flip(0, 4);                 // 区間 [0, 4) を反転する
    std::cout << str(b) << '\n';                              // 1101110011
    std::cout << b.count() << ' ' << b.count(0, 4) << '\n';   // 7 3

    const std::vector<int> v = {0, 1, 1};
    DynamicBitset c(3);
    for (int i = 0; i < 3; ++i) c.set(i, v[i] != 0);   // int の値は bool にして渡す
    DynamicBitset d(3);
    d.set(0, c[1]).set(2, c[0]);                       // ビットの参照を渡すと、そのビットの値が入る
    std::cout << str(c) << ' ' << str(d) << '\n';                // 011 100
}
```

2 つ目の引数が `bool` か、ビットの参照（`DynamicBitset` の `operator[]` の戻り値、`std::vector<bool>` の要素）のときは、点の代入です。それ以外の整数は、区間の右端として扱われます。詳しくは「点と区間の overload」を参照してください。

### ビット演算とシフト

```cpp
#include <iostream>
#include "DataStructure/DynamicBitset.hpp"

void show(const DynamicBitset& x) {
    std::cout << '{';
    bool first = true;
    x.for_each_set_bit([&](int i) {
        if (!first) std::cout << ", ";
        std::cout << i;
        first = false;
    });
    std::cout << "}\n";
}

int main() {
    DynamicBitset a(8), b(8);
    a.set(0).set(1).set(5);                 // {0, 1, 5}
    b.set(1).set(5).set(7);                 // {1, 5, 7}
    show(a & b);                            // {1, 5}
    show(a | b);                            // {0, 1, 5, 7}
    show(a ^ b);                            // {0, 7}
    show(~a);                               // {2, 3, 4, 6, 7}
    std::cout << a.count_and(b) << ' ' << a.intersects(b) << '\n';   // 2 1
    show(a << 2);                           // {2, 3, 7}
    show(a >> 1);                           // {0, 4}
    a.shift_or(3);                          // a |= a << 3
    show(a);                                // {0, 1, 3, 4, 5}
}
```

`a << 2` は添字が 2 増える向きで、長さ 8 をはみ出したビットは捨てます。`a >> 1` は添字が 1 減る向きで、添字 0 のビットは捨てます。

## 操作一覧

$n$ は長さ、$W=\lceil n/64\rceil$ は内部の 64 ビット語の数です。添字と区間は 0 始まりで、区間 $[l,r)$ は半開区間（$0\le l\le r\le n$）です。本体の `set`、`reset`、`flip` などの更新の関数は `DynamicBitset&` を返すので、`x.set(0).set(1)` のようにつなげられます。`resize`、`swap`、`Reference::flip` は `void` を返します。

### 構築と大きさ

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `DynamicBitset x;` | 長さ 0 のビット列 | $O(1)$ |
| `DynamicBitset x(n, fill = false)` | 長さ `n`、全ビットが `fill` のビット列。$n\ge0$ | $O(W)$ |
| `size()`、`empty()` | 長さ $n$（`int`）、$n=0$ か | $O(1)$ |
| `resize(n, fill = false)` | 長さを `n` にする。縮めると上位が切り捨てられ、伸ばすと増えた位置が `fill` になる。$n\ge0$ | $O(W)$ |
| `swap(other)`、コピー、ムーブ | ムーブした元は長さ 0 になる | $O(1)$（コピーは $O(W)$） |

### 点の操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `test(i)`、`x[i]`（`const` なオブジェクト） | 位置 `i` のビットを `bool` で返す | $O(1)$ |
| `x[i]`（`const` でないオブジェクト） | 位置 `i` への参照 `DynamicBitset::Reference`。`bool` への変換、`bool` や別の参照の代入、`flip()` ができる | $O(1)$ |
| `set(i)`、`reset(i)`、`flip(i)` | 位置 `i` を 1 にする、0 にする、反転する | $O(1)$ |
| `set(i, value)` | 位置 `i` を `value` にする。`value` は `bool`、`DynamicBitset::Reference`、`std::vector<bool>::reference` のいずれか | $O(1)$ |

### 区間・全体の操作

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `set(l, r)`、`reset(l, r)`、`flip(l, r)` | $[l,r)$ を 1 にする、0 にする、反転する。`l == r` なら何もしない | $O(1+(r-l)/64)$ |
| `set()`、`reset()`、`flip()` | 全体を 1 にする、0 にする、反転する | $O(W)$ |
| `count()`、`count(l, r)` | 立っているビットの個数（`int`）。全体、$[l,r)$ | $O(W)$、$O(1+(r-l)/64)$ |
| `any()`、`none()` | 立っているビットが 1 つ以上あるか、1 つもないか | 最悪 $O(W)$ |
| `all_set()` | すべて立っているか（`count() == size()`）。長さ 0 では `true` | $O(W)$ |
| `count_and(rhs)` | `(*this & rhs).count()` を、一時オブジェクトを作らずに求める | $O(W)$ |
| `intersects(rhs)` | `(*this & rhs).any()` を、一時オブジェクトを作らずに求める | 最悪 $O(W)$ |

### 検索と列挙

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `find_next(i)` | `i` より大きい最小の、立っているビットの添字。なければ -1 | 最悪 $O(W)$ |
| `find_prev(i)` | `i` より小さい最大の、立っているビットの添字。なければ -1 | 最悪 $O(W)$ |
| `find_first()`、`find_last()` | 最小、最大の立っているビットの添字。なければ -1。`find_next(-1)`、`find_prev(size())` と同じ | 最悪 $O(W)$ |
| `for_each_set_bit(visit)` | 立っているビットの添字を昇順に `visit(i)`（`int`）で渡す | $O(W+\text{立っている個数})$ |

### ビット演算とシフト

長さが違う 2 つのビット列の演算は `std::invalid_argument` を投げます。`==`、`!=` だけは例外を投げず、長さが違えば不一致です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| 論理積、論理和、排他的論理和 | 同じ長さのビット列どうしの演算。演算子は表の下に書きました | $O(W)$ |
| `~x` | 長さ $n$ 以内のビットだけを反転する | $O(W)$ |
| `==`、`!=` | 長さと中身がともに等しいか | $O(W)$ |
| `x << k`、`x >> k`、`<<=`、`>>=` | 添字が `k` 増える向き、減る向きにずらす。はみ出したビットは捨て、空いた位置は 0。`k` は `std::size_t` で、$k\ge n$ なら全部 0 | $O(W)$ |
| `shift_or(k)` | `x` に `x << k` を重ねる（論理和を取る）。追加の領域 $O(1)$ | $O(W)$ |
| `shift_or_right(k)` | `x` に `x >> k` を重ねる（論理和を取る）。追加の領域 $O(1)$ | $O(W)$ |

演算子は、論理積が `x & y`、`x &= y`、論理和が `x | y`、`x |= y`、排他的論理和が `x ^ y`、`x ^= y` です（表では縦棒が区切りと紛れるので、文章に書きました）。`shift_or(k)` は `x |= x << k`、`shift_or_right(k)` は `x |= x >> k` と同じ結果です。

## 制約・計算量・注意点

### 点と区間の overload

`set`、`reset`、`flip` は、引数の組によって点か区間かが決まります。

| 呼び出し | 意味 |
| --- | --- |
| `x.set(i)`、`x.reset(i)`、`x.flip(i)` | 点 `i` の操作 |
| `x.set(i, b)`（`b` が `bool`） | 点 `i` を `b` にする |
| `x.set(i, y[j])`（`y` が `const` でない `DynamicBitset`） | 点 `i` を、`y` の位置 `j` のビットと同じにする |
| `x.set(i, v[j])`（`v` が `std::vector<bool>`） | 点 `i` を、`v[j]` と同じにする |
| `x.set(l, r)`（`r` が `int` などの整数） | 区間 $[l,r)$ を 1 にする |
| `x.reset(l, r)`、`x.flip(l, r)` | 区間 $[l,r)$ を 0 にする、反転する |

- **整数の `0`、`1` は点の値になりません。** `x.set(i, 1)` は「点 `i` を 1 にする」ではなく、区間 $[i,1)$ を 1 にする操作です。$i=0$ なら位置 0 が立ち、$i=1$ なら何も起きず、$i\ge2$ だと $l>r$ で `assert` に失敗します。`x.set(i, 0)` は、$i=0$ なら何も起きず、$i>0$ だと同じく `assert` に失敗します。`std::vector<int>` や `std::string` の値から点を設定するときは、`x.set(i, v[i] != 0)`、`x.set(i, s[i] == '1')` のように `bool` の式にして渡します。
- `std::vector<bool>` の要素と、`DynamicBitset` のビット参照は、そのまま渡せます。`const` な `DynamicBitset` から読むときは `x[i]` が `bool` を返すので、これも渡せます。
- `reset` と `flip` に、値を取る形はありません。`reset(a, b)`、`flip(a, b)` は、常に区間 $[a,b)$ の操作です。

### ビットの参照

- `const` でない `DynamicBitset` の `x[i]` は `Reference` を返します。`auto r = x[i];` では値ではなく参照を持つので、`x` の `resize`、`swap`、ムーブのあとで使えません。値を読むなら `bool b = x[i];` と書きます。
- `x[i] = x[j];` は、`x[j]` のビットの値を `x[i]` に代入します（参照の付け替えではありません）。

### 範囲・例外

- 添字や区間が範囲外のときは `assert` で検出します。`-DNDEBUG` を付けると検査されず、未定義動作です。`test`、`x[i]`、`set(i)`、`reset(i)`、`flip(i)`、区間の操作、`count(l, r)` が対象です。
- `find_next(i)`、`find_prev(i)` の `i` は範囲外でもかまいません。`find_next(i)` は $i\le-1$ なら `find_first()`、$i\ge n-1$ なら -1 です。`find_prev(i)` は $i\le0$ なら -1、$i\ge n$ なら `find_last()` です。
- 全ビットを列挙するときは、`for (int i = x.find_first(); i != -1; i = x.find_next(i))` と書けます。`for_each_set_bit` でも同じ列挙ができ、時間は $O(W+\text{立っている個数})$ です。`for_each_set_bit` の途中で `x` を変更しないでください。
- 長さの負の値は、コンストラクタと `resize` が `std::length_error` で拒否します。
- 長さは `int` です。使う語の領域は約 $n/8$ バイトです。`resize` で縮めたあとも、確保済みの容量が残ることがあります。

### シフトと `shift_or`

- 添字 0 が最下位です。`x << k` はビット $i$ をビット $i+k$ へ動かし、`x >> k` は $i-k$ へ動かします。長さは変わりません。
- `k` は `std::size_t` です。負の `int` を渡すと巨大な値になり、結果は全部 0 です（`shift_or` では変化しません）。
- `shift_or(k)` と `shift_or_right(k)` は、更新前の語だけを参照する向きに走査するので、`*this` に重ねて書いても結果が壊れません。$k=0$ や $k\ge n$ のときは、何も変わりません。
- 部分和 DP で長さが最大の和 $S$ なら、長さ $S+1$ の `dp` に対して `dp.set(0)`、`dp.shift_or(w)` を重さの個数だけ繰り返すと、時間は $O(NS/64)$ です。ABC204 D では、全体の和の半分までで足りるので、長さ `sum / 2 + 1` にして、答えを `sum - dp.find_last()` で求めます。

## Verify

- [AtCoder ABC204 D](https://atcoder.jp/contests/abc204/tasks/abc204_d): 部分和 DP を `shift_or` で更新し、`find_last` で最大の和を求める（`tests/verify/contest_bits_lines/abc204_d.test.cpp`）

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。`tests/contest_bits_lines.cpp` は、長さ 0、63、64、65、127、128、129 などの語の境界を含む複数の長さで、点・区間の操作、ビット演算、`resize`、検索、`shift_or` を、`std::vector<int>` で持つ愚直な実装と乱択で比べます。シフトは、0、1、64 の倍数、長さ以上の量を含めて確認します。
