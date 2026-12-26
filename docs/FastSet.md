---
title: FastSet
documentation_of: //DataStructure/FastSet.hpp
---

## 概要

整数の値域 $[0,n)$ を固定した集合です。要素の追加・削除・所属判定に加えて、`x` 以上で最小の要素（`next_ge`）と `x` 以下で最大の要素（`prev_le`）を、$O(\log_{64} n)$ で求められます。`std::set` の `lower_bound` や、その直前の要素を調べる操作の代わりに使えます。

値域の大きさ $n$ はコンストラクタで決め、後から変えられません。内部は 64 ビット語の階層で、$n$ に比例する領域を常に確保します。値域が $10^{9}$ 程度までで、要素の個数が多い、または更新と前後検索が大量にある場面に向きます。値域が極端に広くて要素が少ない場合は、座標圧縮するか、[RangeSet](https://mkr33m.github.io/mkreem_library/DataStructure/RangeSet.hpp.html) や `std::set` を使ってください。

`#include "DataStructure/FastSet.hpp"` で使えます（C++17 以上）。ビット演算に `__builtin_ctzll` と `__builtin_clzll` を使うので、GCC か Clang が必要です。要素の型は `int` です。

## 使用例

それぞれ `main` を含む独立したプログラムです。出力はコメントに示します。

### 追加・削除・前後検索

```cpp
#include <iostream>
#include "DataStructure/FastSet.hpp"

int main() {
    FastSet s(100);                                         // 値域 [0, 100)
    std::cout << s.insert(3) << s.insert(3) << '\n';        // 10   2 回目は変化しない
    s.insert(64);
    s.insert(99);                                           // 値域の右端 n - 1
    std::cout << s.insert(100) << s.insert(-1) << '\n';     // 00   値域外は何もしない
    std::cout << s.size() << '\n';                          // 3    {3, 64, 99}

    std::cout << s.next_ge(4).value_or(-1) << '\n';         // 64
    std::cout << s.next_ge(64).value_or(-1) << '\n';        // 64   x 自身も含めて探す
    std::cout << s.next_ge(-5).value_or(-1) << '\n';        // 3    負なら最小の要素
    std::cout << s.next_ge(100).value_or(-1) << '\n';       // -1   該当なし
    std::cout << s.prev_le(63).value_or(-1) << '\n';        // 3
    std::cout << s.prev_le(64).value_or(-1) << '\n';        // 64   x 自身も含めて探す
    std::cout << s.prev_le(1000).value_or(-1) << '\n';      // 99   n 以上なら最大の要素
    std::cout << s.prev_le(2).value_or(-1) << '\n';         // -1   該当なし

    std::cout << s.erase(3) << s.erase(3) << s.erase(-1) << '\n';  // 100
    std::cout << s.contains(3) << s.contains(64) << s.contains(1000) << '\n';  // 010
}
```

`insert` と `erase` は、集合が実際に変わったときだけ `true` を返します。すでにある要素の追加、ない要素の削除、値域外の値は `false` です。`contains` も値域外なら例外にせず `false` を返します。

### 全要素の列挙

`next_ge` を繰り返すと、昇順に列挙できます。要素は `n` 未満なので `*x + 1` は溢れません。

```cpp
#include <iostream>
#include "DataStructure/FastSet.hpp"

int main() {
    FastSet s(10, [](int i) { return i % 3 == 0; });   // {0, 3, 6, 9}
    for (auto x = s.next_ge(0); x; x = s.next_ge(*x + 1)) std::cout << *x << ' ';
    std::cout << '\n';                                  // 0 3 6 9
}
```

### 構築・clear・ムーブ

```cpp
#include <iostream>
#include <stdexcept>
#include <vector>
#include "DataStructure/FastSet.hpp"

int main() {
    std::vector<int> calls;
    FastSet t(10, [&](int i) { calls.push_back(i); return i % 3 == 0; });
    std::cout << calls.size() << ' ' << calls.front() << ' ' << calls.back() << '\n';  // 10 0 9
    std::cout << t.size() << '\n';                       // 4

    t.clear();                                           // 要素だけ消え、値域は残る
    std::cout << t.size() << ' ' << t.universe_size() << '\n';  // 0 10
    t.insert(9);

    FastSet u = std::move(t);                            // t は値域 0 の空の集合になる
    std::cout << u.universe_size() << ' ' << u.contains(9) << '\n';   // 10 1
    std::cout << t.universe_size() << ' ' << t.insert(0) << '\n';     // 0 0
    std::cout << t.next_ge(0).has_value() << '\n';       // 0
    t = FastSet(5);                                      // ムーブ後も代入すれば使える
    std::cout << t.insert(4) << '\n';                    // 1

    FastSet empty_universe(0);                           // n = 0 も作れる
    std::cout << empty_universe.insert(0) << empty_universe.contains(0) << '\n';  // 00
    try {
        FastSet bad(-1);
    } catch (const std::length_error&) {
        std::cout << "length_error\n";                   // length_error
    }
}
```

## 操作早見表

$n$ は値域の大きさ、$k$ は階層の層数です。$n=0$ では $k=0$（層なし）、$1\le n\le 64$ では $k=1$ です。$n\ge1$ では $k=\max(1,\lceil\log_{64}n\rceil)$ で、$n\le 2^{30}$ なら高々 5、`int` の範囲でも高々 6 です。$n=0$ では更新も検索も何もしません。`x` は `int` で、範囲外でもかまいません。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `FastSet()` | $n=0$ の空の集合を作ります。 | $O(1)$ |
| `FastSet(n)` | 値域 $[0,n)$ の空の集合を作ります。$n<0$ は `std::length_error`、$n=0$ は可です。 | $O(n/64)$ |
| `FastSet(n, present)` | `present(i)` が真の $i$ からなる集合を作ります。 | $O(n)$ |
| `universe_size()` | $n$ を返します（`int`）。 | $O(1)$ |
| `size()`、`empty()` | 要素の個数（`int`）、空かどうか（`bool`）を返します。 | $O(1)$ |
| `contains(x)` | `x` が要素かを返します（`bool`）。値域外は `false`。 | $O(1)$ |
| `insert(x)` | `x` を加えます。変化したときだけ `true`。 | $O(k)$ |
| `erase(x)` | `x` を除きます。変化したときだけ `true`。 | $O(k)$ |
| `next_ge(x)` | `x` 以上で最小の要素を返します（`std::optional<int>`）。 | $O(k)$ |
| `prev_le(x)` | `x` 以下で最大の要素を返します（`std::optional<int>`）。 | $O(k)$ |
| `clear()` | 要素をすべて除きます。$n$ は変わりません。 | $O(n/64)$ |
| コピー | 全要素と値域を複製します。 | $O(n/64)$ |
| ムーブ | 中身を移します。元は値域 0 の空の集合になります。 | $O(1)$ |

## 仕様と注意点

### 値域と範囲外の値

- 値域 $[0,n)$ は `FastSet(n)` で決まり、変更できません。既定構築は $n=0$ と同じです。
- $n<0$ は `std::length_error` を投げます。$n=0$ は有効で、`insert` は常に `false`、`contains` は `false`、検索は `nullopt` です。
- 範囲外の `insert`、`erase` は何もせず `false` を返します。範囲外の `contains` も `false` です。`INT_MIN` や `INT_MAX` も安全に渡せます。

### next_ge と prev_le

- `next_ge(x)` は `x` 以上、`prev_le(x)` は `x` 以下で、**引数自身を含めて**探します。`x` が要素なら `x` 自身を返します。厳密に大きい、小さい要素を探すときは `next_ge(x + 1)`、`prev_le(x - 1)` とします。ただし `x + 1`、`x - 1` を計算できるのは `int` の範囲内のときだけです。任意の `int` を渡すなら、`x == INT_MAX` の次と `x == INT_MIN` の前は先に `nullopt` と判定し、符号付きオーバーフローを避けてください。値域内の要素から続けて探す場合は溢れません。
- `next_ge` は `x < 0` を 0 として扱うので、最小の要素が返ります。`x >= n` なら `nullopt` です。
- `prev_le` は `x >= n` を $n-1$ として扱うので、最大の要素が返ります。`x < 0` なら `nullopt` です。
- 該当なしは `std::nullopt` です。空の集合や $n=0$ でも同じです。最小と最大の要素は、それぞれ `next_ge(0)`、`prev_le(n - 1)` で得られます（空なら `nullopt`）。
- `.value_or(-1)` で、該当なしを番兵にできます。

### 構築子 `FastSet(n, present)`

- `present(i)` を $i=0,1,\dots,n-1$ の**昇順に 1 回ずつ**呼びます。戻り値は `bool` に変換できる型にしてください。呼び出しの順序に依存する関数オブジェクト（呼び出しを記録するなど）も使えます。
- `present` の戻り値が真の $i$ が要素になります。1 要素ずつ `insert` するより速く、全層を下から一度に作ります。
- $n<0$ のときは、`present` を呼ぶ前に `std::length_error` を投げます。

### clear・size・ムーブ

- `clear()` は要素の個数を 0 にし、値域は変えません。時間は要素の個数ではなく、値域に比例する $O(n/64)$ です。値域が大きく、少数の要素のために何度も `clear()` するなら、入れた要素を覚えておいて `erase` するほうが速くなります。
- `size()` は要素の個数です。値域 $n$ は `universe_size()` で別に得られます。
- ムーブすると、元の集合は値域 0 の空の集合になります。この状態でも、`insert` は `false`、検索は `nullopt` で、代入すれば再び使えます。コピーは元を変えません。

### 計算量と空間

- 第 0 層は各値の有無を 1 ビットで持ちます。第 1 層以降は、直下の層の 64 ビット語それぞれが 0 でないかを 1 ビットで持ちます。最上層が 1 語になるまで重ねるので、層数 $k$ は、$n=0$ なら 0 層、$1\le n\le 64$ なら 1 層、$n>64$ なら $\lceil\log_{64}n\rceil$ です。
- $n$ が $64$、$64^2=4096$、$64^3=262144$、$64^4=16777216$、$2^{30}$ を超えるごとに層が 1 つ増えます。`int` の範囲では高々 6 層で、実質的に定数です。
- `contains` は第 0 層だけを見るので $O(1)$ です。`insert` と `erase` は、語が空と非空の間で切り替わるときだけ上の層を更新するので、最悪で $O(k)$、多くは $O(1)$ です。
- `next_ge` と `prev_le` は、現在の語で `x` より先の側だけを残してビットを調べ、なければ 1 層上で隣の語から先を探します。見つかった層から、各層の最下位（または最上位）のビットをたどって下ります。上り下りで最悪 $O(k)$ です。
- 領域は要素の個数によらず、$n$ だけで決まります。語数は $\lceil n/64\rceil+\lceil n/64^2\rceil+\cdots$ で、約 $n/63$ 語、おおよそ $n/8$ バイトです。目安は次の通りです。

| $n$ | 領域の目安 |
| --- | --- |
| $10^{6}$ | 約 127 KB |
| $10^{8}$ | 約 12.7 MB |
| $10^{9}$ | 約 127 MB |
| $2^{31}-1$（`int` の上限） | 約 270 MB |

- 広くて疎な値域（要素が $10^5$ 個で座標が $10^{9}$ など）では、領域も構築と `clear` の時間も $n$ に比例し、要素数の少なさでは小さくなりません。座標圧縮して $n$ を要素数程度にするか、別のデータ構造を選んでください。

## Verify

- [Library Checker Predecessor Problem](https://judge.yosupo.jp/problem/predecessor_problem): 初期集合を `FastSet(n, present)` で作り、`insert`、`erase`、`contains`、`next_ge`、`prev_le` で答えます（`tests/verify/fast_set/predecessor_problem.test.cpp`）。
- 回帰テスト: `tests/fast_set.cpp`（$n\le 10$ の全部分集合と $x\in[-1,n]$ の全 `x`、層が増える境界 $64$、$4096$、$262144$、$16777216$ の前後、$n=0$ と負の $n$、`INT_MIN` と `INT_MAX`、`std::set` との乱択比較を確認します。`present` の呼び順、`clear` 後の状態、ムーブ後の状態も確かめます）。
