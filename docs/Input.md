---
title: Input
documentation_of: //Others/Input.hpp
---

## 概要

入力を宣言と同時に読むマクロ集と、答えを 1 行で出す `out`・`yesno` です。`INT(n, m);` のように型名のマクロで変数を作って読み、`VI(a, n);` で長さ `n` の `std::vector<int>` を作って読みます。宣言済みの変数、`vector`、`pair`、`tuple` へ読むなら `input::read` を使います。`__int128_t` も読めます（内部で [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) を include するため、別途の include は不要です）。

出力は `out(ans)`、`out(a, b, c)`、`out(v)`、`yesno(ok)` でそのまま書けます。読み取り器を省略した `Graph` の辺入力（`g.read_undirected(m)` など）と `Tree::read_parents` も、同じ入出力を使います。次のように続けて書けます。

```cpp
#include "Graph/Graph.hpp"
#include "Others/Input.hpp"

int main() {
    // 入力例
    // 3 2
    // 1 2
    // 2 3
    INT(n, m);
    Graph<> g(n);
    g.read_undirected(m);   // 辺を読む。1 始まりの入力は 0 始まりに直る
    out(g.edge_count());
    out(n, m);              // "n m" を 1 行
    yesno(n == m);          // Yes / No
    // 出力例
    // 2
    // 3 2
    // No
}
```

通常は `#include "Others/Input.hpp"` で、既定は `std::cin` と `std::cout` です。高速化するには、これを `#include "Others/FastInput.hpp"` に替えるだけです。[FastInput](https://mkr33m.github.io/mkreem_library/Others/FastInput.hpp.html) が [FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) の選択と `Input.hpp` の include をまとめて行います。従来の 3 行（`FastIO.hpp`、`#define INPUT_FASTIO`、`Input.hpp`）でも同じ設定になります。

`default_includes.hpp` を使うときは、その前に `FastInput.hpp` を include します。`Input.hpp` や `default_includes.hpp` を先に include して通常版が確定すると、`FastInput.hpp` はコンパイルエラーになります。`Graph.hpp` と `Tree.hpp` は先に include しても構いません。切り替えても解答本体は変わらず、`INT`、`VI`、`input::read`、`Graph` / `Tree` の既定の辺入力と `read_parents`、`out`、`yesno` がすべて `input::io` を共有します。詳しくは「[FastIO に切り替える](#fastio-に切り替える)」を参照してください。

複数の配列を読むマクロは、末尾の `_` の有無で入力順が変わります。

- 短縮形（`_` なし）: 配列を一つずつ最後まで読みます。`VI3(a, b, c, n)` は a を `n` 個、続けて b を `n` 個、続けて c を `n` 個読みます。`VI4(a, b, c, d, n)` も同じ考え方です。
- 交互読み（`_` あり）: 同じ添字の値をまとめて読みます。`VI3_(a, b, c, n)` は a[0], b[0], c[0], a[1], b[1], ... の順です。

入力が `1 2 3 4 5 6`、`n = 2` のとき、`VI3` は a = {1, 2}、b = {3, 4}、c = {5, 6} になり、`VI3_` は a = {1, 4}、b = {2, 5}、c = {3, 6} になります。

## 使用例

辺のリストを 1 始まりから 0 始まりに直して読む例です。

```cpp
#include "Others/Input.hpp"

int main() {
    // 入力例
    // 3 2
    // 7 8 9
    // 1 2
    // 2 3
    INT(n, m);
    VI(a, n);          // a == {7, 8, 9}
    VI2_D(u, v, m);    // 辺ごとに u, v を読み、全要素から 1 を引く
    long long sum = 0;
    for (int x : a) sum += x;
    out(sum);
    for (int i = 0; i < m; ++i) out(u[i], v[i]);
    // 出力例
    // 24
    // 0 1
    // 1 2
}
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
    out(s, x); // abc 170141183460469231731687303715884105727
}
```

宣言済みの `vector` や `pair` へも読めます。`vector` は `resize` されないので、先に長さを決めます。

```cpp
#include "Others/Input.hpp"

int main() {
    // 入力例
    // 2
    // 3 ab
    // -7 cd
    INT(n);
    std::vector<std::pair<int, std::string>> p(n);
    input::read(p);    // p[0] は 3 と "ab"、p[1] は -7 と "cd"
    out(p[1]); // -7 cd
}
```

[FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) に切り替える例です。`Input.hpp` の代わりに [FastInput](https://mkr33m.github.io/mkreem_library/Others/FastInput.hpp.html) を include する 1 行だけで、解答本体は通常版と同じです。

```cpp
#include "Others/FastInput.hpp"

int main() {
    // 入力例
    // 3
    // 0 0 1
    // 1 0 1
    // 1 0 2
    INT(q);
    VI3_(t, u, v, q);
    for (int i = 0; i < q; ++i) {
        if (t[i] == 1) out(u[i] + v[i]);
    }
    // 出力例
    // 1
    // 2
}
```

## マクロ

`VI`, `VVI`, `VVVI` と `VI2` 〜 `VI5`、`VI2_` 〜 `VI5_` で型 `T` を省略すると `int` です。`VS` は常に `std::string` です。

| マクロ | 宣言と入力順 |
| --- | --- |
| `READ(type, a, b, ...)` | `type` の変数を宣言し、指定順に読みます。 |
| `INT`, `LL`, `DOUBLE`, `LD`, `STRING`, `CHAR` | それぞれ `int`, `long long`, `double`, `long double`, `std::string`, `char` の `READ` です。 |
| `VI(a, n)`, `VI(a, T, n)` | 長さ `n` のベクトル `a` を作り、添字順に読みます。 |
| `VVI(a, h, w)`, `VVI(a, T, h, w)` | $h\times w$ のベクトルを作り、最後の添字が最も速く変わる順で読みます。 |
| `VVVI(a, h, w, d)`, `VVVI(a, T, h, w, d)` | $h\times w\times d$ のベクトルを同じ順で読みます。 |
| `VS(a, n)` | `std::string` を `n` 個、空白区切りで読みます。 |

配列ごとに読む短縮形です。型を指定するときは、配列ごとの長さをすべて書きます。

| マクロ | 長さ | 型 |
| --- | --- | --- |
| `VI2(a, b, n)`, `VI3(a, b, c, n)`, `VI4(a, b, c, d, n)`, `VI5(a, b, c, d, e, n)` | 全配列が `n` | `int` のみ |
| `VI2(a, b, n, m)`, `VI3(a, b, c, n, m, l)`, `VI4(a, b, c, d, n, m, l, k)`, `VI5(a, b, c, d, e, n, m, l, k, j)` | 配列ごと | `int` |
| `VI2(a, b, T, n, m)`, `VI3(a, b, c, T, n, m, l)`, `VI4(a, b, c, d, T, n, m, l, k)`, `VI5(a, b, c, d, e, T, n, m, l, k, j)` | 配列ごと | `T` |

型を指定した共通長は、長さを繰り返して書きます（`VI2(a, b, long long, n, n)`）。

交互読みです。全配列の長さは `n` で、型を省略すると `int` です。

| マクロ | 入力順 |
| --- | --- |
| `VI2_(a, b, n)`, `VI2_(a, b, T, n)` | a[0], b[0], a[1], b[1], ... |
| `VI3_(a, b, c, n)`, `VI3_(a, b, c, T, n)` | a[0], b[0], c[0], a[1], ... |
| `VI4_(a, b, c, d, n)`, `VI4_(a, b, c, d, T, n)` | 4 本を同じ添字ごとに |
| `VI5_(a, b, c, d, e, n)`, `VI5_(a, b, c, d, e, T, n)` | 5 本を同じ添字ごとに |

1 始まりの添字を 0 始まりにして読む `D` 付きの形です。型は `int` のみで、読んだあとに全要素から 1 を引きます。

| マクロ | 内容 |
| --- | --- |
| `INTD(a, b, ...)` | `INT` で読み、各変数から 1 を引きます。 |
| `VID(a, n)` | `VI(a, n)` で読み、全要素から 1 を引きます。 |
| `VI2_D(a, b, n)` 〜 `VI5_D(a, b, c, d, e, n)` | 交互読みの全配列から 1 を引きます。 |

読んだ値が `INT_MIN` だと 1 を引けないため、`std::cin` に `failbit` が立ち、その値はそのままです。型を指定したいときは `VI` などで読んで自分で引きます。

## 注意点

- C++17 以降でコンパイルします。`pair`、`tuple`、`vector` は要素を再帰して読みます。
- 長さは非負で、メモリに載る値にします。0 なら何も読まず、`std::cin` の状態も変わりません。
- 書いた長さの式は、それぞれちょうど 1 回だけ評価されます。`VI(a, n++)` や `VI3(a, b, c, f())` も 1 回です。式は括弧で囲んで展開されるので、`n ? 2 : 0` のような式も使えます。
- マクロの内部にループ変数はないため、`i`, `j`, `k` を長さの式や配列名に使えます（`VI(a, i)`、`VI3(i, j, k, n)`）。
- 宣言と読み込みの複数文に展開されるので、関数の中で使います。波括弧のない `if` や `for` の本体には書きません。
- マクロの引数にカンマを含む型は書けません。`using` で別名を付けます。

```cpp
using P = std::pair<int, int>;
VI(a, P, n);   // VI(a, std::pair<int, int>, n) は引数の数が合わず、コンパイルできない
```

- 計算量は、固定幅の数値で入力 1 要素を定数とすると、`VI` が $O(n)$、`VVI` が $O((h+1)(w+1))$、`VVVI` が $O((h+1)(w+1)(d+1))$ の時間・空間です。長さ 0 でも内側のベクトルや一時配列を作るため、`+1` が付きます。文字列などでは入力の長さも加わり、再帰して読む型は各スカラーや構造に応じた時間がかかります。

## 読み込み関数

```cpp
namespace input {
    template <class T, class... Args>
    void read(T& x, Args&... xs);
}
```

引数を左から順に読み、渡した変数へ格納します。引数は 1 個以上で、戻り値はありません。

- 整数、`double`、`long double`、`std::string`、`char`、`__int128_t`、独自の `operator>>` を持つ型を読めます。`char` は数値ではなく、空白を除いた 1 文字です。
- `std::vector` は `resize` せず、すでにある要素数ぶんを先頭から読みます。要素が `vector`、`pair`、`tuple` でも再帰して読みます。`pair` と `tuple` は要素の並び順です。
- `__int128_t` は空白区切りの 10 進整数（符号付き 128 bit の範囲内）として読み、形式が不正または範囲外なら `failbit` が立ちます。
- 通常版は `std::cin` の状態を確認し、失敗（EOF、形式の不正、範囲外）すると `failbit` が立ちます。すでに `failbit` が立っていれば何も読みません。必要なら `if (!std::cin)` で確認します。失敗したあとの変数の値に依存してはいけません。
- 宣言マクロ（`INT` など）が新しく作る数値は、読み始める前にゼロ初期化されます。`input::read` は、渡された既存の変数を一律には初期化しません。
- FastIO では、整数は型の範囲内の正しい入力が前提で、不正や範囲外を検出する保証はありません（詳しくは下の節）。
- `READ` や `VI` と違い、型にカンマが入っていても使えます。

## 出力

```cpp
template <class... Args> void out(const Args&... xs);
inline void yesno(bool ok);
```

| 呼び出し | 出力 |
| --- | --- |
| `out(ans)`, `out(a, b, c)` | 値を空白 1 個で区切り、1 行で出します。 |
| `out(v)` | `vector`、`array`、`pair`、`tuple` を再帰的に展開し、全要素を空白区切りの 1 行にします。 |
| `out()`、空の配列 | 改行だけを出します。空の配列の前後に余分な空白は入りません。 |
| `yesno(ok)` | `Yes` または `No` を 1 行で出します。 |

- 文字は文字のまま、`bool` は通常 `1` / `0` で出ます。`std::string` や `const char*` はそのまま出ます。
- 実数、符号付き 128 bit 整数、`operator<<` を持つ独自型も出せます。FastIO では実数などを `std::cout` の `flags` と `precision` で整形します（`std::cout << std::fixed << std::setprecision(3);` が効きます）。整数は FastIO では常に 10 進です。
- 計算量は要素数と出力の長さに比例します。独自型の `operator<<` の時間は加わります。
- 対話形式の問題では FastIO に切り替えず、通常版を使います。

```cpp
std::vector<int> v = {1, 2, 3};
out(v);                                        // 1 2 3
out(std::make_pair('A', "bc"), 4);             // A bc 4
out(std::vector<std::vector<int>>{ {1}, {}, {2, 3} }); // 1 2 3
out();                                         // （空行）
yesno(v.size() == 3);                          // Yes
```

## FastIO に切り替える

既定は `std::cin` と `std::cout` です。大きな入出力では [FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) を使えます。[FastInput](https://mkr33m.github.io/mkreem_library/Others/FastInput.hpp.html) を include するのが簡単な方法です。

```cpp
#include "Others/FastInput.hpp"  // Input.hpp の代わり。default_includes.hpp を使うなら、その include の前に置く
```

従来の 3 行でも切り替えられます。

```cpp
#include "Others/FastIO.hpp"
#define INPUT_FASTIO
#include "Others/Input.hpp"      // default_includes.hpp を使うなら、その include の前に置く
```

- `FastInput.hpp` は上の 3 行と同じ設定をします。`Input.hpp` や `default_includes.hpp` の後に include すると、通常版が確定済みなのでコンパイルエラーになります。
- 3 行で書くときは、`INPUT_FASTIO` を `Input.hpp` を include する前に定義します。`default_includes.hpp` も内部で `Input.hpp` を include します。`FastIO.hpp` はそれより前に include します。
- `Graph.hpp` や `Grid.hpp` など、標準入出力を使うライブラリは先に include しても構いません。ただし、使う前に上の設定を済ませ、プログラムを構成するすべての翻訳単位で同じ設定にします。
- `input::io` が共有の `FastIO` で、すべてのマクロ、`input::read`、`out`、`yesno`、そして読み取り器を渡さない `Graph` / `Tree` の辺入力、`Tree` の `read_parents` や `Grid`、`PrefixSum2D`、`Segtree2D`、`AhoCorasick` の `read`、`Grid` の `print` / `write`、`RangeSet` の `output` の標準入出力がこの 1 個を使います。他のストリームや、`Graph` に明示的に渡す読み取り器の仕様は従来どおりです。`input::io.write(x)` で直接出力もできます。`FastIO` の読み書きと注意は FastIO のページを参照してください。
- 標準入力は先読みされるため、同じ入出力を `cin`、`cout`、`scanf`、`printf`、`getchar` や別の `FastIO` と混ぜないでください。特に `out` と `cout` は混ぜないでください。`input::io` を直接呼ぶのは構いません。先読みがあっても、`INT` の直後に `Graph` の辺入力などで続きを読めます。
- `CHAR` と `char` は文字を読みます。整数と `std::string` は高速な経路で、整数や文字列の配列は一括で読みます。`double` や `__int128_t` など、それ以外の型は同じバッファから 1 語を取り出し、ストリーム抽出で読みます。独自の `operator>>` には 1 語だけが渡されます。
- 整数は、型の範囲内の正しい空白区切りの 10 進数であることを前提とします。範囲外や不正な入力の結果は保証しません。入力が足りないときは `std::cin` に `failbit` が立ちます。

実際に使っている例は `tests/verify/input/unionfind.test.cpp` と、`Graph.hpp` を先に include して `INT` と `g.read` を続けて使う `tests/verify/connectivity_geometry/scc.test.cpp` です。
