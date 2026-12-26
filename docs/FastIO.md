---
title: FastIO
documentation_of: //Others/FastIO.hpp
---

## 概要

空白区切りの十進整数を大量に読み書きするための、バッファ付きの入出力クラスです。読み込みは `read`、出力は `write`（区切り文字を変えるなら第 2 引数、文字だけなら `put`）を使います。C++17 以降が必要です。

[Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) と `default_includes` には変更がありません。`FastIO` は必要なときに自分で include してください。文字列や浮動小数点数は扱えません。

## 使用例

```cpp
#include "Others/FastIO.hpp"

int main() {
    // 入力例
    // 3
    // 1 2
    // 10 20
    // 9223372036854775808 9223372036854775807
    FastIO io;
    int t;
    if (!io.read(t)) return 1;
    while (t--) {
        unsigned long long a, b;
        if (!io.read(a, b)) return 1;
        io.write(a + b);
    }
    // 出力例
    // 3
    // 30
    // 18446744073709551615
}
```

区切りや改行を自分で制御する例です。

```cpp
#include "Others/FastIO.hpp"
#include <vector>

int main() {
    // 入力例
    // 4
    // -5 0 +7 12
    FastIO io;
    int n;
    io.read(n);
    std::vector<int> a(n);
    for (int& x : a) io.read(x);
    for (int i = 0; i < n; ++i) io.write(a[i], i + 1 < n ? ' ' : '\n');
    // 出力例
    // -5 0 7 12
}
```

EOF まで読むときは `read` の戻り値を条件にします。

```cpp
FastIO io;
long long x, sum = 0;
while (io.read(x)) sum += x;
io.write(sum);
```

実際に使っているコードは [tests/verify/fast_io/many_aplusb.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/fast_io/many_aplusb.test.cpp) にあります。境界の確認は [tests/fast_io.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/fast_io.cpp) を参照してください。

## API

```cpp
explicit FastIO(std::FILE* in = stdin, std::FILE* out = stdout);

template <class... Args>
bool read(Args&... xs);

template <class T>
void write(T x, char sep = '\n');
void put(char c);
void flush();
```

| 操作 | 内容 |
| --- | --- |
| `FastIO(in, out)` | 入力元と出力先を指定します。既定は `stdin`、`stdout` です。コピーはできません。 |
| `read(xs...)` | 空白区切りの整数を左から順に読みます。全て読めたら `true` です。 |
| `write(x, sep)` | `x` を十進で書き、続けて `sep` を 1 文字書きます。`sep` の既定は改行です。 |
| `put(c)` | 1 文字をそのまま書きます。 |
| `flush()` | バッファを書き出し、出力先に `fflush` します。 |

## 入力

`read` は引数を左から順に 1 つずつ読み、1 つでも読めなければそこで止まって `false` を返します。途中で EOF になった場合、それより左の変数には値が入り、残りの変数は変更されません。入力が空白だけ、または空のときも `false` で、その後に呼んでも `false` のままです。

```cpp
// 入力が "-0 +0007 \r\n" のとき
int a = 8, b = 9, c = 10;
bool ok = io.read(a, b, c);
// ok == false、a == 0、b == 7、c == 10
```

- 区切りは ASCII の空白類（スペース、タブ、改行など）で、任意の個数を許します。
- 数値の前には `+` を付けられます。`-` は符号付きの型だけで使えます。先頭に `0` が何個続いてもかまいません。
- 型は `bool` を除く標準の符号付き・符号なし整数型で、64 bit までです。`char` 系も文字ではなく整数として読みます。
- 入力は型の範囲内の正しい十進整数であることを前提とします。桁あふれや、符号以外の数字でない文字を含む入力の結果は保証しません。符号付きの最小値（`INT64_MIN` など）は読めます。

## 出力

`write` は `bool` を除く標準の整数型（64 bit まで）を受け取ります。数と区切りは内部の 64 KiB のバッファに溜まります。`write` は書き込む前にバッファの残りが 22 バイト未満なら、それまでの分を `out` へ書き出します。`put` は、バッファが満杯のときに書き出してから 1 文字を追加します。

```cpp
io.write(x);        // "x\n"
io.write(x, ' ');   // "x "
io.put('\n');       // "\n"
```

`flush()` はバッファを書き出したうえで `fflush(out)` まで行います。デストラクタは未出力の分があるときだけバッファを `fwrite` し、`fflush` はしません。通常の終了なら標準ライブラリが `stdout` を閉じるときに出ますが、次の点に注意してください。

- `exit` や `std::quick_exit` などでスコープを抜けずに終了すると、デストラクタが呼ばれず、バッファの出力は失われます。`main` から `return` してください。
- 出力を即座に相手に見せたいとき、あるいは `out` を `fclose` する前には、明示的に `flush()` を呼びます。

## 注意点

- **他の入出力との混在**: 同じ `FILE*` に対して `cin`、`scanf`、`getchar`、`printf`、`cout` などを併用しないでください。入力は先読みでバッファに取り込み、出力は溜めてから書くため、順序や内容が崩れます。同じ `FILE*` に複数の `FastIO` を作るのも避けます。`Input.hpp` のマクロも `std::cin` を使うので、`stdin` に対して併用できません。
- **対話式の問題には不向き**: 入力は 1 回の `fread` で最大 64 KiB を先読みします。応答を待つ対話形式の問題では、読み込みが終わらずに止まります。
- **`FILE*` の寿命**: 渡した `in`、`out` は `FastIO` より長く有効で、`FastIO` は `fclose` しません。`out` を自分で開いた場合は、先に `FastIO` を破棄（スコープを抜ける）してから `fclose` してください。`fclose` した後にデストラクタが未出力分を書くと、閉じた `FILE*` へ書き込むことになります。
- **サイズ**: オブジェクトは入力と出力のバッファで約 128 KiB あります。ローカル変数でも使えますが、複数作るなら全体の大きさに注意してください。

## 計算量

`read` と `write` は 1 回あたり数値の桁数に比例し、全体では入出力の総バイト数 $B$ に対して $O(B)$ です。`fread`、`fwrite` の呼び出しは約 64 KiB ごとです。追加の領域は上のバッファ（約 128 KiB）だけです。
