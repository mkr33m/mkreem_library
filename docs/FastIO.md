---
title: FastIO
documentation_of: //Others/FastIO.hpp
---

## 概要

空白区切りの十進整数と文字列を大量に読み書きするための、バッファ付きの入出力クラスです。読み込みは `read` を使い、整数、`std::string`、それらの `std::vector`・`std::array`・配列をまとめて渡せます。1 文字ずつ読むなら `read_char` です。空白や NUL を含む生のバイト列は `read_bytes` で読み、`write_bytes` で区切りなしに書けます。出力は `write`（区切り文字を変えるなら第 2 引数、文字だけなら `put`）のほか、1 行に複数の値を出す `writeln`、配列を区切って出す `write_range` があります。ポインタと個数で配列の途中や他のライブラリの領域へ読むなら `read_n`、桁を空白でそろえた 1 行を出すなら `write_padded` を使います。入力が Linux の通常ファイルなら、読み始める前に `try_map_input` を呼ぶと、ファイルをメモリにマップして読めます。C++17 以降が必要です。

`FastIO` 本体は [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) とは独立しており、単体でも使えます。`Input.hpp` の標準入出力（`INT` などのマクロ、`out`、`yesno`）は、既定では `std::cin` / `std::cout` を使います。`#include "Others/Input.hpp"` を [FastInput](https://mkr33m.github.io/mkreem_library/Others/FastInput.hpp.html)（`#include "Others/FastInput.hpp"`）に替えるだけで、解答本体を変えずに、共有の `input::io` へ切り替わります。`default_includes.hpp` を使うなら、その前に `FastInput.hpp` を置きます。従来の 3 行（`FastIO.hpp`、`#define INPUT_FASTIO`、`Input.hpp`）でも同じ切り替えができます（「Input.hpp との併用」を参照）。`FastIO` 自身は浮動小数点数を扱えません。[Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html) と [Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html) の辺の読み込み（`read_*`）には、`FastIO` を明示的に渡せます。渡さない場合は `Input.hpp` の設定に従います。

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

文字列、配列、文字を読み、複数の値を 1 行に出す例です。

```cpp
#include "Others/FastIO.hpp"
#include <string>
#include <vector>

int main() {
    // 入力例
    // 3
    // 10 20 30
    // abc
    // x 65
    FastIO io;
    int n;
    io.read(n);
    std::vector<int> a(n);   // 要素数を決めてから渡す
    std::string s;
    char c, d;
    io.read(a, s);           // a = {10, 20, 30}、s = "abc"
    io.read_char(c);         // c = 'x'（空白を飛ばして 1 バイト読む）
    io.read(d);              // d = 65（char でも read は整数として読む）
    io.write_range(a);
    io.writeln(s, c, d, "end");
    io.write(d);
    // 出力例
    // 10 20 30
    // abc x A end
    // 65
}
```

長さが分かっているバイト列を、そのまま読み書きする例です。

```cpp
#include "Others/FastIO.hpp"
#include <string>

int main() {
    // 入力例（改行は LF の 1 バイトとする。2 行目は空白を含む 5 バイト）
    // 5
    // a b c
    FastIO io;
    int n;
    io.read(n);                        // 直後の改行も 1 バイト消費する
    std::string s(n, '\0');
    std::size_t got = io.read_bytes(s.data(), s.size());   // s == "a b c"、got == 5
    s.resize(got);
    io.write_bytes(s);                 // 区切りなし
    io.put('\n');
    // 出力例
    // a b c
}
```

入力ファイルをマップし、配列を `read_n` で読み、`write_padded` で幅をそろえて出す例です。`try_map_input` が `false` でも、そのまま通常の読み込みで同じ結果になります。

```cpp
#include "Others/FastIO.hpp"
#include <cstdint>
#include <vector>

int main() {
    // 入力例（ファイルからのリダイレクトで渡す。パイプなら通常の読み込みになる）
    // 5
    // 3 14 159 2653 58979
    FastIO io;
    io.try_map_input();                    // 最初の読み込みより前に呼ぶ。戻り値は無視してよい
    int n;
    if (!io.read(n)) return 1;
    std::vector<std::uint32_t> a(n);
    if (!io.read_n(a.data(), a.size())) return 1;
    io.write_padded(a.data(), a.size(), 6);   // 各数を幅 6 に右寄せし、空白 1 個で区切る
    io.write_range(a);                        // 空白 1 個だけで区切る
    // 出力例（1 行目は先頭に空白 5 個）
    //      3     14    159   2653  58979
    // 3 14 159 2653 58979
}
```

`Graph` の辺を `FastIO` で読む例です。第 1 引数に `io` を渡します。

```cpp
#include "Graph/Graph.hpp"
#include "Others/FastIO.hpp"

int main() {
    // 入力例
    // 3 3
    // 1 2 5
    // 2 3 7
    // 1 3 20
    FastIO io;
    int n, m;
    if (!io.read(n, m)) return 1;
    Graph<long long> g(n);
    if (!g.read_weighted_undirected(io, m)) return 1;   // 頂点は 1 始まりで読み、0 始まりで追加する
    const auto res = g.dijkstra(0, false);              // 経路は不要なので trace を切る
    io.write_range(res.dist);
    // 出力例
    // 0 5 12
}
```

実際に使っているコードは [tests/verify/fast_io/many_aplusb.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/fast_io/many_aplusb.test.cpp) と [tests/verify/contest_graph_io/shortest_path.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/contest_graph_io/shortest_path.test.cpp) にあります。`try_map_input`、`read_n`、`write_padded` を [ConvolutionWorkspace](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html) と組み合わせた呼び出しは [tests/verify/convolution/convolution_mod.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/convolution/convolution_mod.test.cpp) にあります。`FastIO` で読んだ値を `a().data()` へ直接書き込み、結果を幅 9 で出しています。境界の確認は [tests/fast_io.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/fast_io.cpp) と [tests/contest_graph_io.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/contest_graph_io.cpp) を参照してください。

## API

```cpp
explicit FastIO(std::FILE* in = stdin, std::FILE* out = stdout);

bool try_map_input();                                  // 読み始める前に 1 回だけ呼ぶ
template <class... Args>
bool read(Args&... xs);
template <class T>
bool read_n(T* p, std::size_t n);
bool read_char(char& c);
std::size_t read_bytes(char* dst, std::size_t n);

template <class T>
void write(T x, char sep = '\n');                      // T は bool を除く整数型
void write(std::string_view s, char sep = '\n');
template <class T>
void write_int(T x);                                   // write(x, sep) と同じ整数型。区切りなし
void write_padded(const std::uint32_t* p, std::size_t n, unsigned width);
template <class Range>
void write_range(const Range& a, char sep = ' ', char last = '\n');
template <class... Args>
void writeln(const Args&... xs);
void write_bytes(std::string_view s);
void put(char c);
void flush();
```

| 操作 | 内容 |
| --- | --- |
| `FastIO(in, out)` | 入力元と出力先を指定します。既定は `stdin`、`stdout` です。コピーはできません。 |
| `try_map_input()` | 入力が Linux の通常ファイルで、位置が先頭なら、ファイル全体を読み取り専用でマップします。マップできたら `true`、できなければ `false` で、その場合は通常の読み込みを続けます。 |
| `read(xs...)` | 空白区切りの整数と文字列を左から順に読みます。整数、`std::string`、それらの `std::vector`・`std::array`・配列を渡せます。全て読めたら `true` です。 |
| `read_n(p, n)` | `p` から始まる `n` 個の整数または `std::string` を左から順に読みます。全て読めたら `true`、途中で EOF なら `false` です。`n` が 0 なら何もせず `true` です。 |
| `read_char(c)` | 空白を飛ばして 1 バイトを `c` に読みます。読めなければ `false` で、`c` は変わりません。 |
| `read_bytes(dst, n)` | 現在位置から空白や NUL も含めて最大 `n` バイトを `dst` に読み、実際に読んだバイト数を返します。NUL 終端は付けません。 |
| `write_bytes(s)` | `s` を区切りなしでそのまま書きます。 |
| `write(x, sep)` | 整数は十進で、文字列はそのまま書き、続けて `sep` を 1 文字書きます。`sep` の既定は改行です。`char` も十進の数値で書きます。 |
| `write_int(x)` | `write(x, sep)` と同じ整数型を十進で書き、区切りは一切付けません。`char` も数値です。 |
| `write_padded(p, n, width)` | `uint32_t` の列 `p[0..n)` を、各数を幅 `width` に空白で右寄せし、1 個の空白で区切って 1 行に書きます。最後に改行を書きます。`n` が 0 なら改行だけです。 |
| `write_range(a, sep, last)` | `a` の要素を `sep` で区切って書き、最後に `last` を書きます。`a` が空なら `last` だけです。 |
| `writeln(xs...)` | 値を空白区切りで書き、改行で終えます。引数がなければ改行だけです。 |
| `put(c)` | 1 文字をそのまま書きます。 |
| `flush()` | バッファを書き出し、出力先に `fflush` します。 |

## 入力

`read` は引数を左から順に読み、1 つでも読めなければそこで止まって `false` を返します。途中で EOF になった場合、それより左の変数には値が入り、残りの変数は変更されません。入力が空白だけ、または空のときも `false` で、その後に呼んでも `false` のままです。

```cpp
// 入力が "-0 +0007 \r\n" のとき
int a = 8, b = 9, c = 10;
bool ok = io.read(a, b, c);
// ok == false、a == 0、b == 7、c == 10
```

- 区切りは 0x20 以下のバイト（スペース、タブ、改行、`\r` など）で、任意の個数を許します。
- 数値の前には `+` を付けられます。`-` は符号付きの型だけで使えます。先頭に `0` が何個続いてもかまいません。
- 整数型は `bool` を除く標準の符号付き・符号なし整数型で、64 bit までです。浮動小数点数と 128 bit 整数は読めません。
- 入力は型の範囲内の正しい十進整数であることを前提とします。桁あふれや、符号以外の数字でない文字を含む入力の結果は保証しません。符号付きの最小値（`INT64_MIN` など）は読めます。

### 内部の高速化

読める入力と結果は、高速化の有無で変わりません。

- リトルエンディアンの GNU 互換コンパイラでは、64 bit 整数は先頭のブロックを最大 8 桁までまとめて変換します。さらに 8 桁以上が続き、続く 8 バイトも全て数字なら、その 8 桁もまとめて変換します。
- x86-64 の GCC/Clang で実行時に AVX2 が使えるとき、`read(a, b)` に `int` 2 個、または `unsigned` 2 個だけを渡すと、2 数を 1 回で変換する経路を試します。条件は、バッファの残りが 32 バイト以上で、現在位置から符号込みで各 1〜11 バイトの 2 数が空白 1 バイトで区切られ、2 個目の直後にも区切りがあることです。
- 同じく x86-64 の GCC/Clang で実行時に AVX2 が使えるとき、`read(a, b)` に 64 bit 整数 2 個（符号の異なる組も可）を渡すと、2 数を 1 回で変換する別の経路を試します。条件は、バッファ内の現在位置が 32 以上で、残りが 48 バイト以上、符号込みで各 1〜20 バイトの 2 数が空白 1 バイトで区切られ、2 個目の直後にも区切りがあることです。通常の 1 個読みは従来どおりです。
- 上の条件に合わない場合は、位置を変えずに通常の 1 個ずつの読み込みに戻ります。2 個目の前で EOF になる入力では、1 個目だけに値が入って `false` を返す動作も同じです。

### 文字列と配列

`std::string` は、区切りまでの 1 語をそのまま読みます。長さに制限はなく、バッファより長くてもかまいません。文字コードは見ず、UTF-8 などもバイト列として読みます。読めなかったときは `false` を返し、文字列は変更されません。

`std::vector`、`std::array`、`T[N]` を渡すと、すでにある要素数ぶんだけ先頭から順に読みます。`resize` はしないので、要素数は読む前に決めておきます。なお、x86-64 の GCC/Clang で実行環境が AVX2 に対応していれば、長さ 32 以上の `std::vector<unsigned>` と `std::vector<int>` は一括で読む高速な経路になります。読める入力と結果は同じで、`int` では `-` や `+` の符号も従来どおり読めます。`std::vector<unsigned>` で 7〜9 桁の数が連続するときは、区切りの位置を照合したうえで、最大 8 個ずつまとめて変換します。条件に合わない入力は、従来の一括読みか 1 個ずつの読み込みになり、結果は変わりません。長さ 32 以上の 64 bit 整数の `std::vector` も、同じ環境では 2 個ずつ変換する上の `read(a, b)` の経路を使い、合わない箇所は 1 個ずつ読みます。それ以外の型の `vector` や `std::array`、配列は従来の経路です。要素は整数か `std::string` で、`char` は整数として読みます。`std::vector<bool>` は使えません。途中で EOF になったら `false` で、読めた要素までに値が入り、残りは変わりません。

```cpp
// 入力が "17 -3" のとき
std::vector<int> xs(3, 5);
bool ok = io.read(xs);
// ok == false、xs == {17, -3, 5}
```

### 文字

`read(char&)` は他の整数型と同じく、`65` のような数値を読んで `char` に入れます。文字そのものを読むときは `read_char(c)` を使います。区切りの空白は飛ばし、続けて 1 バイトを読むので、`AB` のように空白なしで並んだ文字も 1 つずつ読めます。`read_char` が読むのは 1 バイトだけで、UTF-8 の多バイト文字は途中で切れます。この場合は `std::string` で読んでください。

### バイト列

`read_bytes(dst, n)` は、区切りを飛ばさず現在位置から最大 `n` バイトを読みます。空白、改行、NUL もデータとして `dst` に入ります。先読み済みの分を先にコピーし、足りない分は入力元から `fread` で `dst` へ直接読みます。

- `dst` には `n` バイト以上書き込める領域を渡します。
- 戻り値は実際に読んだバイト数で、EOF なら `n` より小さくなります。`n` が 0 なら何もせず 0 を返します。
- NUL 終端は付けません。`dst` の先頭 `戻り値` バイトより後ろは変わりません。
- 整数や文字列を `read` した直後に区切りが 1 バイトあれば、`read` がそれを読み終えているので、`read_bytes` は区切りの次から始まります。`read_char` は区切りを飛ばしてから 1 バイト読むのに対し、`read_bytes` は何も飛ばしません。
- 数値や文字列の `read` が消費する区切りは、直後の 1 バイトだけです。区切りが連続していれば、2 バイト目以降の空白は `read_bytes` のデータに含まれます。改行が CRLF のまま変換されずに届くと、`\r` だけが消費され、残りの `\n` が `read_bytes` のデータの先頭に入ります。上の例は改行が LF の 1 バイトである入力を前提としています。

### ポインタと個数で読む（read_n）

`read_n(p, n)` は、`p[0]` から `p[n - 1]` へ順に読みます。`std::vector` を `read` に渡したときの読み込みと同じ処理で、`vector` 以外の領域にも直接読めます。たとえば `new[]` で確保した配列、配列の途中、他のライブラリが持つ `std::uint32_t` の領域です。`T` は `read` と同じく `bool` を除く 64 bit までの整数か `std::string` です。

- `p` には `n` 個の要素を書ける領域を渡します。`n` が 0 のときは `p` を参照せず、何も読まずに `true` を返します。
- 全部読めたら `true` です。途中で EOF になったら `false` で、読めた要素までに値が入り、残りは変わりません。`n` が 1 以上で EOF の後に呼んだときも `false` です。
- 要素数 32 以上で AVX2 が使える場合の一括読みの条件は、上の `std::vector` と同じです。読める入力と結果は変わりません。

```cpp
// 入力が "7 -1 4" のとき
long long buf[4] = {9, 9, 9, 9};
bool ok = io.read_n(buf + 1, 3);
// ok == true、buf == {9, 7, -1, 4}
io.read_n(buf, 0);   // 何もしない。true
```

### 入力ファイルのマップ（try_map_input）

`try_map_input()` は、入力が Linux の通常ファイルのとき、ファイル全体を読み取り専用（`MAP_PRIVATE`）でマップします。以後の `read`、`read_n`、`read_char`、`read_bytes` は、`fread` ではなくマップした内容から読みます。標準入力がファイルへのリダイレクト（`./a.out < input.txt`）なら、通常はマップできます。読める入力と結果、EOF の扱いは、マップしない場合と同じです。

呼び出す位置は、最初の読み込みより前です。戻り値は次のとおりです。

- `true`: マップできました。ファイル全体が入力として使われます。
- `false`: マップしていません。何も変わらないので、そのまま通常の読み込みを続けられます。戻り値を使わずに呼び捨てても安全です。

次のときは `false` になります。

- Linux 以外の環境（常に `false`）。
- 入力が通常ファイルではない（パイプ、端末など）。
- ファイルが空、またはサイズが `INT_MAX` バイトを超える。
- 入力の位置がファイルの先頭ではない。
- すでに何かを読んだ後（`read`、`read_bytes` などを 1 回でも呼んだ後）。
- すでにマップ済み。2 回目以降の呼び出しは `false` を返しますが、最初のマップはそのまま有効です。
- `mmap` が失敗した。

マップ中の注意点です。

- 入力ファイルは `FastIO` を破棄するまで変更しません。書き換えや切り詰めをした場合の動作は保証しません。
- マップは `FastIO` のデストラクタで解除します。`FILE*` の読み込み位置は進まず、先頭のままです。
- 同じ `FILE*` を、`cin`、`scanf`、`getchar` や別の `FastIO` など、他の入力処理で読まないでください。それらはファイルの先頭から読み始めるので、マップした `FastIO` と食い違います。
- `read_bytes` は、マップした内容の残りより多くは読めません。残りが `n` バイトより少なければ、少ないバイト数を返します。

## 出力

`write` は `bool` を除く標準の整数型（64 bit まで）と、文字列（`std::string`、`std::string_view`、`const char*`、文字列リテラル）を受け取ります。数と区切りは内部の 64 KiB のバッファに溜まります。整数の `write` は書き込む前にバッファの残りが 22 バイト未満なら、それまでの分を `out` へ書き出します。文字列は `write_bytes` で書いたあとに `sep` を 1 文字出力します。`put` は、バッファが満杯のときに書き出してから 1 文字を追加します。

```cpp
io.write(x);        // "x\n"
io.write(x, ' ');   // "x "
io.write("abc");    // "abc\n"
io.put('\n');       // "\n"
```

リトルエンディアンの GNU 互換コンパイラで `int` が 32 bit の環境では、整数の出力に、約 40000 + 256 バイトの共有の定数表を使います。4 桁ごとの表を、符号付き整数と 64 bit 整数の出力にも使います。64 bit 整数は 4 桁ごとの商を互いに独立に計算します。17〜20 桁の数では、先頭 1〜4 桁用に 1845 × 8 = 14760 バイトの定数表も加わります。表は全ての `FastIO` で共有するので、オブジェクトの大きさは変わりません。32 bit または 64 bit の整数の `std::vector` を渡した `write_range` は、1 要素につき区切りを含めて次の最大バイト数を見込みます。バッファの残りがこれ未満のときだけ書き出してから、入る分ずつまとめて書きます。出力の内容は変わりません。

| 要素の型 | 最大幅 |
| --- | --- |
| 32 bit の符号なし整数 | 11 バイト（10 桁と区切り） |
| 32 bit の符号付き整数 | 12 バイト（符号、10 桁、区切り） |
| 64 bit の整数 | 21 バイト |

`write_bytes(s)` は区切りを付けずに `s` だけを書きます。`s` が空なら何もしません。バッファに入りきらなければ先に溜まった分を書き出してから `s` を溜めます。64 KiB（65536 バイト）以上の `s` は、溜まった分を先に書き出したうえで、バッファを経由せず直接 `fwrite` します。`write(s, sep)` は `write_bytes(s)` に続けて `sep` を出力します。出力の順序は常に呼び出し順です。

```cpp
io.write_bytes("ab");                  // "ab"
io.write_bytes(std::string_view{});    // 何も書かない
io.write("cd", '!');                   // "cd!"
```

`write_padded(p, n, width)` は、`std::uint32_t` の列を 1 行に出します。各数の前に、桁数が `width` に足りない分だけ空白を置き（右寄せ）、数どうしを空白 1 個で区切り、行末に改行を書きます。

- 引数は `const std::uint32_t*`、個数 `n`、最小の幅 `width`（`unsigned`）です。`p` から `n` 個を読むだけで、保持しません。`int` や `long long` の配列は渡せません。
- `width` より桁数が多い数は切り詰めず、そのまま書きます。`width` が 0 なら空白を置きません。
- 戻り値はなく、バッファの扱いは他の出力と同じです。`n` が 0 のときは `p` を参照せず、改行 1 文字だけを書きます。
- 出力される空白は、区切りの 1 個と、各数の左側の詰め物です。先頭の数も幅にそろえるので、行頭に空白が入ることがあります。
- AVX2 が使える環境で `width` が 9 のときは、9 桁以内の数を 8 個ずつまとめて書く経路を使います。10 桁の数が混ざる箇所は 1 個ずつ書き、どの場合も出力は上の説明どおりです。

```cpp
std::vector<std::uint32_t> a{1, 23, 456};
io.write_padded(a.data(), a.size(), 4);   // "   1   23  456\n"
io.write_padded(a.data(), a.size(), 0);   // "1 23 456\n"
io.write_padded(nullptr, 0, 4);           // "\n"
```

**厳密な書式の出力には使わないでください。** 問題の出力形式が「空白 1 個区切り、行頭と行末に空白なし」のように厳密に決まっている場合、`write_padded` の出力は、行頭の空白や、2 個以上連続する空白を含みます。そのため、判定が空白を無視しない問題では不正解になります。そのときは `write_range(a)` を使います。空白を無視してトークンで比較する判定でだけ、`write_padded` が使えます。

`writeln` は渡した値を空白で区切り、最後に改行を書きます。`write_range` は配列や `std::vector` の要素を `sep` で区切って並べ、最後に `last` を書きます。どちらも要素に整数と文字列を使えます。

```cpp
std::vector<int> a{1, 2, 3};
io.writeln(x, "ok", a.size());       // "x ok 3\n"
io.write_range(a);                   // "1 2 3\n"
io.write_range(a, ',', ';');         // "1,2,3;"
io.write_range(std::vector<int>{});  // "\n"
io.writeln();                        // "\n"
```

`char` の扱いは関数で異なります。`write(c)` は従来どおり十進の数値で、`put(c)` は文字そのままです。`writeln` と `write_range` は、型がちょうど `char` の値を文字として書きます（`signed char` と `unsigned char` は数値です）。`bool` は書けません。

```cpp
char c = 'A';
io.write(c);               // "65\n"
io.put(c);                 // "A"
io.writeln(c, 7, "x");     // "A 7 x\n"
```

`flush()` はバッファを書き出したうえで `fflush(out)` まで行います。デストラクタは未出力の分があるときだけバッファを `fwrite` し、`fflush` はしません。通常の終了なら標準ライブラリが `stdout` を閉じるときに出ますが、次の点に注意してください。

- `exit` や `std::quick_exit` などでスコープを抜けずに終了すると、デストラクタが呼ばれず、バッファの出力は失われます。`main` から `return` してください。
- 出力を即座に相手に見せたいとき、あるいは `out` を `fclose` する前には、明示的に `flush()` を呼びます。

## Graph・Tree の読み込み

`Graph` の `read_undirected`、`read_directed`、`read_weighted_undirected`、`read_weighted_directed` は、第 1 引数に `FastIO` を渡すと `std::cin` の代わりに `io.read` で辺を読みます。`Tree` も同じ名前の関数で、`io` の後ろの引数は頂点の `padding` だけです。

```cpp
Graph<long long> g(n);
bool ok1 = g.read_undirected(io, m);             // m 本の辺を "u v" の形で読む
bool ok2 = g.read_weighted_directed(io, m, 0);   // "u v w"、頂点は 0 始まり
Tree<long long> t(n);
bool ok3 = t.read_weighted_undirected(io);       // n - 1 本の辺 "u v w"
```

- 頂点は既定（`padding = 1`）で 1 始まりとして読み、0 始まりで追加します。0 始まりの入力なら `0` を渡します。
- 戻り値は `bool` で、全部読めたら `true` です。途中で EOF になると `false` で、`Graph` にはそこまでに読んだ辺が残ります。`Tree` は `false` のとき `build()` を呼びません。
- `io` を明示的に渡す形では、名前付きの `read_undirected`、`read_directed` は重みを読まないので、`Graph<double>` や `Tree<__int128>` でも辺を読めます。一方、汎用の `read(io, ...)` は、実行時の `weighted` が `false` でも重みを読む側と読まない側の両方をコンパイルします。そのため、重み付きの版と同じく、`FastIO` で読むなら `T` は `bool` 以外の 64 bit 以下の整数型である必要があります。
- 重み付きの版も重みを `io.read` で読むので、同じく `T` は `bool` 以外の 64 bit 以下の整数型です。
- `Graph` に `FastIO` 以外の独自の `Reader` を渡す場合は、`io.read(int&)` などの呼び出しの結果が式として `bool` に変換できる必要があります。
- `io` を渡さない形（`g.read_undirected(m)` など）は、[Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定に従います。既定は `std::cin`、`FastInput.hpp`（または `INPUT_FASTIO`）で切り替えていれば `input::io` で、`INT(n, m);` の直後でも続けて読めます。この高速モードでは重みも `Input` 経由で読むので、`double` などの `T` でも読めます。明示的に `io` を渡す形の仕様と、重みの型の制約は従来どおりです。

## Input.hpp との併用

`Input.hpp` のマクロ（`INT`、`VI` など）、`out`、`yesno` は既定で `std::cin` / `std::cout` を使います。高速版に切り替えるには、`#include "Others/Input.hpp"` を次の 1 行に替えます。

```cpp
#include "Others/FastInput.hpp"   // default_includes.hpp を使うなら、その前に置く
```

従来どおり 3 行で書いてもかまいません。`FastInput.hpp` はこの 3 行と同じ設定をします。

```cpp
#include "Others/FastIO.hpp"
#define INPUT_FASTIO
#include "Others/Input.hpp"   // default_includes.hpp を使うなら、その前に上の 2 行を置く
```

- 切り替えると、マクロ、`input::read`、`out`、`yesno`、`Graph` と `Tree` の既定の辺入力（`read_undirected(m)`、`read_parents` など）は、共有インスタンス `input::io`（`FastIO` 1 個）で標準入出力を扱います。`input::io.write` も使えます。
- **include 順**: 通常版の `Input.hpp` や `default_includes.hpp` を先に include して確定させると、`FastInput.hpp` はコンパイルエラーになります。`Graph.hpp` と `Tree.hpp` は先に include してもかまいません。`Grid` なども同様に先に include できますが、使う前に上の設定を済ませ、全翻訳単位で統一してください。対話式の問題では切り替えません。
- 明示的に `FastIO` や `Reader` を渡す形と `write_int` の仕様は、切り替えても変わりません。
- `out` は整数を十進で書き、`bool` は `1`/`0`、文字は文字のまま出します。実数は `std::cout` の `flags` と `precision` を反映して書きます。符号付き 128 bit 整数 `__int128_t` は、これらに関係なく常に十進表記です。`FastIO` を自分でも作る場合は、同じ `stdin` を読まないでください。`input::io` を直接使うなら混在できます。
- 整数と `std::string` は `FastIO` の高速な経路で読みます。`CHAR` は `read_char` で 1 文字読みます。浮動小数点数や `__int128_t` などは、同じバッファから空白区切りの 1 語を取り出し、ストリーム抽出で変換します。
- 範囲内の正しい空白区切りの入力を前提とします。

## 注意点

- **他の入出力との混在**: 同じ `FILE*` に対して `cin`、`scanf`、`getchar`、`printf`、`cout` などを併用しないでください。入力は先読みでバッファに取り込み、出力は溜めてから書くため、順序や内容が崩れます。同じ `FILE*` に複数の `FastIO` を作るのも避けます。`Input.hpp` は既定では `std::cin` / `std::cout` を使うので、`stdin` / `stdout` を使う `FastIO` と併用できません。`FastInput.hpp`（または `INPUT_FASTIO`）で切り替えた場合、`Input.hpp`、`out`、`yesno`、`Graph`、`Tree` などの標準入出力は共有の `input::io` を使うので、別の `FastIO` や直接の `cin` / `cout` とは併用できません。特に `out` と `cout` を混ぜないでください。
- **マップした入力との混在**: `try_map_input` が `true` を返した後は、入力ファイルを書き換えず、同じファイルを他の入力処理で読まないでください。マップ中は `FILE*` の位置が進みません。詳しくは「入力ファイルのマップ」にあります。
- **対話式の問題には不向き**: 入力は 1 回の `fread` で最大 64 KiB を先読みします。応答を待つ対話形式の問題では、読み込みが終わらずに止まります。
- **`FILE*` の寿命**: 渡した `in`、`out` は `FastIO` より長く有効で、`FastIO` は `fclose` しません。`out` を自分で開いた場合は、先に `FastIO` を破棄（スコープを抜ける）してから `fclose` してください。`fclose` した後にデストラクタが未出力分を書くと、閉じた `FILE*` へ書き込むことになります。
- **サイズ**: オブジェクトは入力と出力のバッファで約 128 KiB あります。ローカル変数でも使えますが、複数作るなら全体の大きさに注意してください。

## 計算量

`read` と `write` は 1 回あたり数値の桁数（文字列なら長さ）に比例し、全体では入出力の総バイト数 $B$ に対して $O(B)$ です。`read_bytes` と `write_bytes` は、バイト数 $n$ に対して $O(n)$ 時間、追加の領域は定数です。`read_n(p, n)` は `n` 個の `read` の合計です。`write_padded(p, n, width)` は、桁数と詰め物の空白の総数に比例し、$O(n + \text{出力のバイト数})$ です。`write_range` と `writeln` は、各要素の `write` の合計です。`try_map_input` は `fstat` と `mmap` を 1 回ずつ呼ぶだけで、ファイルの内容を一括でコピーしません。マップした領域は入力ファイルの大きさと同じだけ仮想アドレス空間を使い、`FastIO` を破棄すると解除されます。マップ中は `fread` を呼びません。`FILE*` のモード（バッファリングなど）は変更しません。通常のバッファリングでは、`fread`、`fwrite` の呼び出しは約 64 KiB ごとです。ただし、`read_bytes` の先読み済みで足りない分は、任意の大きさで `dst` へ直接 `fread` します。`write_bytes` と文字列の `write` も、64 KiB 以上の文字列は直接 `fwrite` します。追加の領域は、`FastIO` 1 個あたりの入出力バッファ（約 128 KiB）と、条件を満たす環境で全 `FastIO` が共有する定数表だけです。主な共有表は次の 3 つで、使う経路によって必要になるものが異なります。

- リトルエンディアンの 32 bit `int` 向けの出力表: 約 40000 + 256 バイト
- 64 bit 整数の 17〜20 桁の出力で、先頭 1〜4 桁に使う表: 14760 バイト
- AVX2 での `unsigned` の一括入力（`read_dense`）が使う表: `head[256]`、`tail[1024]`、`select[243][64]` を合わせて 25,792 バイト

どの表の大きさも入力の長さに依存しないので、追加の領域の合計も入力の長さに依存しません。ただし `try_map_input` が `true` のときは、上の領域に加えて、入力ファイルの大きさ（`INT_MAX` バイト以下）のマップが付きます。
