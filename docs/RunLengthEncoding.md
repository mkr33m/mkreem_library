---
title: RunLengthEncoding
documentation_of: //Algorithm/RunLengthEncoding.hpp
---

## 概要

同じ値が連続する部分（ラン）で列を扱います。

- ランごとに処理したいなら `for_each_run`。値と半開区間 $[l, r)$ が渡されます。
- (値, 長さ) の列にまとめるなら `run_length_encode`。
- (値, 長さ) の列から元に戻すなら `run_length_decode`。

「連続する同じ文字を 1 つにまとめる」「各文字の最長連続長を調べる」「連長が一致するか比べる」といった問題に使えます。添字は 0-indexed です。

## 使用例

```cpp
#include <cassert>
#include <string>
#include <utility>
#include <vector>
#include "Algorithm/RunLengthEncoding.hpp"

int main() {
    // 圧縮
    std::string s = "aaabbc";
    auto runs = run_length_encode(s);
    assert((runs == std::vector<std::pair<char, int>>{ {'a', 3}, {'b', 2}, {'c', 1} }));

    // 復元。値が char なら std::string、それ以外は std::vector<T>
    assert(run_length_decode(runs) == s);
    std::vector<std::pair<int, int>> r{ {7, 2}, {8, 1} };
    assert((run_length_decode(r) == std::vector<int>{7, 7, 8}));
    // 返す型を指定することもできる
    auto v = run_length_decode<std::vector<char>>(runs);
    assert(v.size() == 6);

    // ランごとの処理。f(value, l, r) が呼ばれ、極大な [l, r) が左から順に渡される
    std::vector<int> a{1, 1, 2, 2, 2, 1};
    int best = 0, value = 0;  // 最長のランの長さと値
    for_each_run(a, [&](int x, int l, int r) {
        if (r - l > best) {
            best = r - l;
            value = x;
        }
    });
    assert(best == 3 && value == 2);
}
```

## 操作表

`n` は列の長さです。

| 関数 | 返り値 | 内容 | 時間 |
| --- | --- | --- | --- |
| `for_each_run(a, f)` | `void` | 極大な同じ値の区間 $[l, r)$ ごとに `f(a[l], l, r)` を左から呼ぶ | $O(n)$ |
| `run_length_encode(a)` | `std::vector<std::pair<A::value_type, int>>` | (値, 長さ) の列 | $O(n)$ |
| `run_length_decode(runs)` | `std::string` または `std::vector<T>` | 元の列。`run_length_decode<Result>(runs)` で型を指定 | $O(\text{ラン数}+\text{出力の長さ})$ |

## 仕様

### for_each_run と run_length_encode

- `a` は `size()` と `operator[]` が使える容器（`std::vector`, `std::string`, `std::array` など）で、要素は `==` で比べられる型です。`run_length_encode` はさらに `A::value_type` が必要なので、生配列は渡せません。
- 連続の判定は、ランの先頭要素 `a[l]` と `==` で比べて行います。同値とみなすのは `==` が真の間だけで、浮動小数点数の NaN は自分自身とも等しくないので、1 要素ずつのランになります。
- 空の列では `f` は一度も呼ばれず、`run_length_encode` は空を返します。
- 長さは `int` です。要素数が `INT_MAX` を超えると `assert` で止まります（`NDEBUG` では未定義動作です）。
- `f` に渡される値は `a[l]` そのものです。`f` の中で `a` を変更しないでください。

### run_length_decode

- 引数は `const std::vector<std::pair<T, Count>>&` です。`{ {'a', 3} }` のような初期化子リストを直接渡すと型を推論できないので、`std::vector<std::pair<char, int>>` のように型を書いてから渡します。
- 戻り値の既定は、`T` が `char` なら `std::string`、それ以外は `std::vector<T>` です。`Result` を指定するときは、`reserve`、`insert(end, count, value)`、`max_size` を持つ型（`std::vector`, `std::string`）にしてください。`std::deque` など `reserve` のない型は使えません。
- 長さ $0$ のランは何も出力しませんが、走査はするので時間には含まれます。長さが負なら `assert` で止まります（`NDEBUG` では未定義動作です）。出力の長さが `max_size` を超えるときも同様です。
- `Count` は整数型で、`int` より広い型の長さ（`long long` など）も使えます。
- 隣り合うランが同じ値でも、まとめずにそのまま並べます。`run_length_decode(run_length_encode(a))` は、元の要素列を復元します。ただし `== a` が常に成り立つわけではありません。復元の型は `std::string` や `std::vector<T>` で、`a` が `std::vector<char>` や `std::array` だと型が違うので直接比べられません。また要素に NaN があると `==` は偽になります。要素列として同じかどうかで確かめてください。`run_length_encode(run_length_decode(runs))` は、長さ $0$ のランや値が同じ隣接ランがあると `runs` と一致しません。

## 計算量

時間は `for_each_run` と `run_length_encode` が $O(n)$、`run_length_decode` が長さ $0$ のランも含めて $O(\text{ラン数}+\text{出力の長さ})$ です。追加メモリは結果の大きさに比例します。
