---
title: Input
documentation_of: //Others/Input.hpp
---

## 概要

型を指定して複数の変数や配列を読み込めます。宣言から始めるなら `INT`、`VI`、既存の変数に読み込むなら `input::read` を使います。

## 使用例

```cpp
#include "Others/Input.hpp"

// 入力例
// 3 10
// 7 8 9
INT(n, x);
VI(a, int, n);
// n == 3、x == 10、a == {7, 8, 9}
```

`__int128_t` も `READ` や `input::read` で読めます。

```cpp
#include "Others/Input.hpp"

int main() {
    // 入力例
    // abc 170141183460469231731687303715884105727
    STRING(s);
    __int128_t x;
    input::read(x);
    std::cout << s << ' ' << x << '\n'; // abc 170141183460469231731687303715884105727
}
```

## 読み込み関数

```cpp
namespace input {
    template <typename T>
    void read(T& t);
    template <typename T, typename... Args>
    void read(T& t, Args&... args);
}
```

各引数を左から順に `std::cin >>` で読み、渡した変数へ格納します。`Input.hpp` は内部で [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) をインクルードするため、`__int128_t` を `READ` や `input::read` で読むときに別途インクルードする必要はありません。`__int128_t` は空白区切りの 10 進整数（符号付き 128 bit の範囲内）として読み、形式が不正または範囲外なら `std::cin` に `failbit` が立ちます。入力の成功は個別には返さないため、必要なら `std::cin` の状態を確認します。$k$ 引数なら $k$ 回の抽出を行います。

## マクロ

```cpp
READ(type, ...)
INT(...)
LL(...)
DOUBLE(...)
LD(...)
STRING(...)
CHAR(...)

VI(vec, type, a)
VI2(vec1, vec2, type, a, b)
VI3(vec1, vec2, vec3, type, a, b, c)
VI4(vec1, vec2, vec3, vec4, type, a, b, c, d)
VI5(vec1, vec2, vec3, vec4, vec5, type, a, b, c, d, e)
VI2_(vec1, vec2, type, a)
VI3_(vec1, vec2, vec3, type, a)
VI4_(vec1, vec2, vec3, vec4, type, a)
VI5_(vec1, vec2, vec3, vec4, vec5, type, a)
VVI(vec, type, a, b)
VVVI(vec, type, a, b, c)
```

| マクロ | 宣言と入力順 |
| --- | --- |
| `READ` | `type` の変数を宣言し、指定順に読みます。 |
| `INT`, `LL`, `DOUBLE`, `LD`, `STRING`, `CHAR` | それぞれ `int`, `long long`, `double`, `long double`, `std::string`, `char` の `READ` です。 |
| `VI` | 長さ `a` の一次元ベクトルを作り、添字順に読みます。 |
| `VI2`, `VI3`, `VI4`, `VI5` | 指定した長さの各ベクトルを、一つずつ最後まで読みます。 |
| `VI2_`, `VI3_`, `VI4_`, `VI5_` | 同じ長さ `a` の各ベクトルを作り、同じ添字の値をまとめて読みます。 |
| `VVI`, `VVVI` | 大きさ $a\times b$、$a\times b\times c$ のベクトルを作り、最後の添字が最も速く変わる順で読みます。 |

配列サイズは非負で、マクロ内の `int` ループで扱える値とします。サイズ引数は複数回評価され得るため、副作用のない式を使ってください。抽出の回数は要素数に等しく、配列の保持空間は要素数と内側ベクトルの個数に比例します。宣言と複数文に展開するため、波括弧を省いた条件分岐の本体などでは使わないでください。

`VI` 系は内部のループ変数 `i`, `j`, `k` を使い、サイズ引数は括弧なしで展開されます。サイズ式に `i`, `j`, `k` という名前の変数を使うと衝突し、`?:` などの優先順位の低い演算子を含む式は括弧で囲まないと意図通りに展開されません。たとえば `VI(a, int, i)` は読めないため、別名の変数に一度入れます。

```cpp
INT(i);
int len = i;
VI(a, int, len); // len 個の要素を a に読む
```
