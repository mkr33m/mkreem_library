---
title: FastInput
documentation_of: //Others/FastInput.hpp
---

## 概要

`#include "Others/FastInput.hpp"` の 1 行だけで、[Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の読み込みマクロ（`INT(n);`、`VI(a, n);` など）を [FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) で動かします。大きな入力を読むときは、これを include します。出力は、`out(...)`、`yesno(ok)`、共有の `FastIO` である `input::io` の `write` が使えます。`Graph` や `Tree` の既定の辺入力、`Tree::read_parents` も同じ `input::io` から読みます。

`Input.hpp` と同じマクロと `input::read` を、そのまま使えます。使い方は Input のページを参照してください。

## 使用例

```cpp
#include "Others/FastInput.hpp"

int main() {
    // 入力例
    // 3
    // 4 5 6
    INT(n);
    VI(a, n);          // a == {4, 5, 6}
    long long sum = 0;
    for (int x : a) sum += x;
    out(sum);
    // 出力例
    // 15
}
```

`FastIO.hpp` の include と `INPUT_FASTIO` の定義は不要です。`out(sum);` は `sum` と改行を出力します。`input::io.write(x)` も同様に使えます。`main` から `return` して終了すると、バッファの出力が書き出されます。

## 使い方

- `FastInput.hpp` は内部で `FastIO.hpp`、`INPUT_FASTIO` の定義、`Input.hpp` を順に処理します。マクロと `input::read` は、すべて 1 個の `input::io` から読みます。
- `default_includes.hpp` を別に include する必要はありません。併用するなら、`FastInput.hpp` を先に include します。
- 通常版の `Input.hpp`（`std::cin` を使う版）を先に include していると、コンパイルエラーになります。`FastInput.hpp` を最初に書いてください。
- `INT`、`VI`、`input::read`、`Graph` と `Tree` の既定の辺入力、`Tree::read_parents`、`out`、`yesno` は、すべて `input::io` を共有します。`Graph.hpp` と `Tree.hpp` は `FastInput.hpp` の前後どちらに include しても構いません。
- 標準入力は先読みされます。`cin`、`scanf`、`getchar` や別の `FastIO` で標準入力を読まないでください。`input::io` を直接呼ぶのは構いません。
- 出力は `out`、`yesno`、`input::io.write` を使ってください。同じ標準出力に、これらと `cout` を混ぜないでください。
- 従来の `#include "Others/FastIO.hpp"`、`#define INPUT_FASTIO`、`#include "Others/Input.hpp"` の方法も使えます。
- 整数は、型の範囲内の正しい空白区切りの 10 進数を前提とします。入力が足りないときは `std::cin` に `failbit` が立ちます。詳しい読み方の注意は、Input と FastIO のページの「FastIO に切り替える」「Input.hpp との併用」にあります。

## 計算量

固定幅の整数を読む場合、配列を読む時間と、それを格納する領域は、要素数に比例します。

実際に使っているコードは [tests/verify/input/unionfind.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/input/unionfind.test.cpp) にあります。
