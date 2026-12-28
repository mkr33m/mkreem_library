---
title: Debug
documentation_of: //Others/Debug.hpp
---

## 概要

式と値を `[L8] x = 7` のように一行で出力する、デバッグ用のヘッダーです。`#define LOCAL` を `Debug.hpp` より前に置いたときだけ有効になり、`LOCAL` なしで提出すると、すべての `debug...(...)` が引数ごと消えます。配列・`pair`・`map` などを入れ子のまま表示でき、表・区間・ビット・差分・表明の専用マクロもあります。出力先の既定は `std::cout` です。答えを標準出力に出す問題では、`debug::set_output(std::cerr)` で出力先を分けてください。

## 使用例

`debug(a, b, ...)` は `式 = 値` を縦棒で区切って一行に出します。`[L8]` は呼び出し位置の行番号です。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <vector>

int main() {
    int x = 7;
    std::vector<int> xs{2, 4};
    debug(x, xs);
}
```

```text
[L8] x = 7 | xs = [2, 4]
```

標準エラー出力へ出すと、答えと混ざりません。次の例では `ans = 6` が標準エラー出力、`6` が標準出力に出ます。行番号が要らないので `set_show_line(false)` を呼んでいます。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <iostream>

int main() {
    debug::set_output(std::cerr);
    debug::set_show_line(false);
    int ans = 6;
    debug(ans);
    std::cout << ans << '\n';
}
```

## 早見表

| 書き方 | 内容 |
| --- | --- |
| `debug(a, b, ...)` | 式と値を一行で出す |
| `debug_if(cond, ...)` | `cond` が真のときだけ出す |
| `debug_first(k, ...)` | その行を通った最初の $k$ 回だけ出す |
| `debug_grid(g)`、`debug_grid(g, r1, r2, c1, c2)` | 2 次元配列、`Grid`、`Matrix` を行と列の番号つきの表で出す |
| `debug_slice(a, l, r)`、`debug_bits(x, n)` | 配列の区間 $[l,r)$ を添字つきで出す。整数や `bitset` の下位 $n$ ビットを出す |
| `debug_diff(a, b)`、`debug_diff_first(a, b)` | 二つの値の差分を出す |
| `debug_assert(cond, ...)`、`debug_assert_eq(a, b, ...)` | 食い違ったら値を出して `abort` する |
| `DEBUG_FIELDS(メンバー, ...)` | 構造体の中に書き、`debug` で読める形にする |

添字は $0$ 始まりで、区間は半開区間 $[l,r)$ です。範囲外の指定は切り詰められ、エラーにはなりません。

## 有効化と提出時の扱い

`LOCAL` は `Debug.hpp` を最初に読み込む `#include` より前に定義します（`default_includes.hpp` や `all_includes.hpp` 経由でも同じです）。`-DLOCAL` でもかまいません。インクルードガードがあるので、`LOCAL` なしで一度読み込むと、後から有効にはできません。`LOCAL` なしで提出すると、次のようになります。

- `debug...(...)` は何もしない文になり、引数は評価されません。デバッグ用にだけ存在する変数を書いても通りますが、`debug(++cnt)` の副作用も起きません。本処理に使う式は渡さないでください。
- `DEBUG_FIELDS(...)` は消え、`debug::set_...` は何もしません（`set_file` は常に `false` を返します）。`Initialize_DebugOutput()` も何もしない関数として呼べます。
- 標準ヘッダーを読み込まず、大域変数も持たないので、`std::vector` や `std::cerr` は自分で `#include` してください。`LOCAL` のときは、`Debug.hpp` が表示に必要な標準ヘッダーを読み込みます。

## 出力先と設定

次の関数は `debug` 名前空間にあるので、呼ぶときは `debug::set_output(std::cerr)` のように `debug::` を付けます。

| 関数 | 既定値 | 内容 |
| --- | --- | --- |
| `set_output(std::ostream&)` | `std::cout` | 出力先を切り替える。参照を保持するだけなので、出力が終わるまで生かしておく |
| `set_file(const std::string&)` | なし | ファイルを新しく開き（既存の内容は消える）、出力先にして `true` を返す。開けなければ `false` で、出力先は変わらない。出力はバッファされるので、強制終了すると末尾が失われることがある |
| `set_show_line(bool)` | `true` | 先頭に行番号 `[L8]` を付ける |
| `set_precision(int)` | `12` | 浮動小数点数の有効桁数。$1$ 以上 $100$ 以下に丸める |
| `set_symbolic(bool)` | `true` | `1000390039` を `INF`、`1000000039000000039` を `LLINF` と表示する |
| `set_max_elements(size_t)` | `64` | 表示する要素数の上限 |
| `set_max_chars(size_t)` | `16384` | 一回の出力の最大バイト数 |
| `set_max_depth(size_t)` | `12` | 入れ子の深さの上限 |

- `max_elements` を超えると、要素数が分かり双方向に進める列（`vector`・`array`・`deque`・`list`・`set`・`map`・C 配列）は、先頭と末尾を半分ずつ残して途中を `...` にします。奇数なら先頭が一つ多くなります。`unordered_set` や `forward_list` のように前にしか進めない型は、先頭の `max_elements` 件だけです。省略したとき、要素数が分かる型には `(size=N)` が付きます。たとえば `set_max_elements(4)` で $0$ から $9$ の `vector` を出すと、`[0, 1, ..., 8, 9] (size=10)` です。
- `max_chars` は位置表示を含む一回の出力をバイト数で切り詰め、末尾の最大 3 文字を `...` にします。末尾の改行は数えません。複数バイトの文字は途中で切れることがあります。
- `max_depth` は最上位を深さ $0$ として、この深さ以上の入れ子を `...` にします。
- 表の行と列、`debug_slice` の件数、`debug_diff` の差分の件数、`debug_bits` の `set` の個数にも `max_elements` が使われます。

## `debug(...)` の書式

- 引数ごとに `式 = 値` を作り、前後に空白を置いた縦棒でつないで一行にします。式は書いたとおりの文字列です。引数なしの `debug()` は位置表示だけを出すので、通過の確認に使えます。
- 引数は一度だけ評価され、値は参照で受け取ります。コピーも変更もしません。
- 式は、括弧・波括弧・角括弧・文字列や文字のリテラルの外にあるカンマで分けます。テンプレート引数のカンマは見分けられないため、分けた数が引数の数と合わないときは、式全体を一つの見出しにして値を `, ` で並べます。たとえば `debug(std::pair<int, int>{x, 6}, x)` は `std::pair<int, int>{x, 6}, x = (5, 6), 5` と出ます。式を `( )` で囲めば、個別に表示されます。

### 表示できる型

| 種類 | 表示 |
| --- | --- |
| 整数、`bool`、`char` | `7`、`-3`、`true`、`'x'`（`char` の改行などは `'\n'` のようにエスケープ） |
| 浮動小数点数 | `3.0` は `3`、`1.0 / 3` は `0.333333333333` |
| `string`、`string_view`、`const char*`、`char` の配列 | `"a\"b"`（引用符・`\`・制御文字はエスケープ。`char*` と配列は `\0` の手前まで） |
| `vector`、`array`、`deque`、`list`、C 配列など | `[1, 2, 3]` |
| `set`、`multiset`、`unordered_set`、`map`、`unordered_map` | `{1, 2}`、`{"k": [1, 2]}` |
| `pair`、`tuple`、`optional`、`variant` | `(1, 'x')`、`optional(5)`、`nullopt`、`variant<0>(3)` |
| `bitset<N>` | `00000101`（上位ビットから $N$ 文字） |
| `queue`、`stack`、`priority_queue` | `queue(size=3, front=41, back=47)`、`stack(size=3, top=47)`、`priority_queue(size=3, top=47)`。大きさと端の要素だけで、元は変更せず、コピーもしない。要素数と端の取得は $O(1)$ だが、端の値の表示にかかる時間は別。空なら `queue(size=0)` |
| enum、ポインタ、`operator<<` を持つ型 | enum は基底の整数値、ポインタはアドレス（`nullptr` は `nullptr`）、ほかはその出力 |
| 上のどれでもない型 | `<unprintable>` |

- 整数の絶対値が `1000390039` か `1000000039000000039` のとき、`INF`・`LLINF`（負なら `-INF`・`-LLINF`）と表示します。[macros](https://mkr33m.github.io/mkreem_library/Others/macros.hpp.html) の `INF`・`LLINF` と同じ値で、型を問わず、容器の要素にも働きます。値そのものを見たいときは `set_symbolic(false)` にします。
- `__int128_t` と `__uint128_t` は、`Debug.hpp` が自分で十進数にして表示します。[INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) は不要で、`#include` の前後も問いません。INT128 は、`std::cin`・`std::cout` で符号付き `__int128_t` を読み書きしたいときだけ使います（符号なしには対応しません）。`Debug.hpp` の表示は符号なしにも対応します。`Math/ModInt.hpp` の `ModInt998244353` や `StaticModInt<M>` などの modint は `val()` の値を表示します。`T::mod()` と、整数を返す `const` の `val()` を持つ型（外部の ACL の modint を含む）も同じです。
- `tests/verify/debug/many_aplusb_128bit.test.cpp` は、`set_symbolic(false)` にして `debug::debug_print(a + b)` で 128 bit の和を出力します。答えそのものを出すときは、`INF` への置き換えを止めてください。

### 自作の構造体

構造体の中に `DEBUG_FIELDS(メンバー, ...)` を書くと、`{from = 0, to = 1}` の形で表示されます。`class` では `public:` の位置に書きます。末尾の `;` は不要です。`operator<<` や `begin()`・`end()` があっても、こちらが優先されます。

```cpp
#define LOCAL
#include "Others/Debug.hpp"

struct Edge {
    int from, to;
    DEBUG_FIELDS(from, to)
};

int main() {
    debug::set_show_line(false);
    Edge e{0, 1};
    debug(e);
}
```

```text
e = {from = 0, to = 1}
```

## 絞り込み

- `debug_if(cond, ...)` は、`cond` が真のときだけ出します。`cond` は毎回評価し、続く引数は出力するときだけ評価します。
- `debug_first(k, ...)` は、その行を通った最初の $k$ 回だけ出します。$k\le 0$ なら出さず、`k` は毎回評価します。回数は、マクロを書いた位置ごと、スレッドごとに数えます。再帰をまたいでも、同じ位置のカウンターは共有されます。

## 表・区間・ビット

- `debug_grid(g)` は、`vector<vector<T>>`、`vector<string>`、`array`、C 配列などの 2 次元配列、[Grid](https://mkr33m.github.io/mkreem_library/String/Grid.hpp.html)、[Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) を、行と列の番号つきの表で出します。`Grid`・`Matrix` は先頭に `2x2` のように縦×横が付きます。`debug_grid(g, r1, r2, c1, c2)` は、行 $[r_1,r_2)$、列 $[c_1,c_2)$ だけを出します。
- `debug_slice(a, l, r)` は、`a[i]` と `std::size` が使える配列（`vector`、`array`、`string`、C 配列など）の区間 $[l,r)$ を `[1: 20, 2: 30]` の形で出します。
- `debug_bits(x, n)` は、整数（128 bit を含む）や `std::bitset<N>` の下位 $n$ ビットを `0b00000101 (popcount=2, set=[0, 2])` の形で出します。`n` を省くと全ビットです。`set` は立っているビットの番号です。
- 負の $l$・$r_1$・$c_1$ は $0$ に、長さを超えた $r$・$r_2$・$c_2$ は長さにします。空になる区間や表は `[]` です。行の長さがそろっていなくてもかまいません。`debug_bits` の $n$ は $0$ から型の幅までに丸め、負の整数は 2 の補数のビットで表示します。
- 表は、行と列をそれぞれ `max_elements` まで表示し、超えた分は `...` にします。表示する範囲のセルだけを文字列にするので、大きな表の一部を見る用途に向きます。見出しは引数全体の文字列です。`vector<vector<T>>` などでは `=` の後ろに空白が一つ付きます（例では省略）。`Grid` と `Matrix` では、そこに `2x2` が入ります。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <vector>

int main() {
    std::vector<std::vector<int>> g{ {1, 2, 3}, {4, 5, 6}, {7, 8, 9} };
    debug_grid(g, 1, 3, 0, 2);
    std::vector<int> a{10, 20, 30, 40};
    debug_slice(a, 1, 3);
    unsigned mask = 5;
    debug_bits(mask, 8);
}
```

```text
[L7] g, 1, 3, 0, 2 =
  | 0 1
1 | 4 5
2 | 7 8
[L9] a, 1, 3 = [1: 20, 2: 30]
[L11] mask, 8 = 0b00000101 (popcount=2, set=[0, 2])
```

## 差分と表明

- 一致のときは、どれも何も出しません。`debug_diff(a, b)` は、食い違うと、すべての差分（`max_elements` 件まで）と件数を出して続行します。`debug_diff_first(a, b)` は、最初の差分だけを出して続行します。
- `debug_assert(cond, ...)` は `Assertion failed: cond` と続く引数の値を、`debug_assert_eq(a, b, ...)` は `Assertion failed: a == b`、最初の差分、続く引数の値を出し、`std::abort()` で終了します。`assert` と違って `NDEBUG` でも消えず、`LOCAL` がなければ消えます。位置表示には `set_show_line` に関係なくファイル名が付き、`[main.cpp:L8]` の形になります。
- 差分は `[添字] 左 != 右` の形で、`debug_diff` は最後に `2 differences` のような件数を付けます（$1$ 件なら `1 difference`）。長さが違えば、短い方の長さの位置に `length mismatch:` が出ます。両方で `std::size` が使えると `length mismatch: 2 != 3` のように長さの数値、`forward_list` などでは `left ended`（左が先に終わった）か `right ended` が続きます。`max_elements` を超えた分は `...` で、件数は全体の数です。
- 列（`vector`・`array`・`string`・C 配列など）は、入れ子も含めて添字つきで 1 要素ずつ比べます。`char` の配列だけは、比較の前に最初の `\0` か配列の末尾までの長さを調べ、その範囲を比べます。`set`・`map`・`pair`・構造体は全体を `==` で比べ、違えば両方を出します。浮動小数点数は誤差を許さず、`==` で比べます。符号の違う整数どうしは値で比べます（`-1` と `4294967295u` は異なります）。
- 続く引数（`...`）は、失敗したときだけ評価され、`名前 = 値` の形で出ます。`a`・`b`・`cond` は一度だけ評価されます。引数の区切りは括弧の外のカンマなので、`std::vector<int>{1, 2}` のようにカンマを含む式は `( )` で囲みます。

ファイル名を `main.cpp` としたとき、次のプログラムは `debug_assert_eq` で止まります。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <vector>

int main() {
    std::vector<int> fast{1, 2, 3}, brute{1, 2, 4};
    int seed = 7;
    debug_assert_eq(fast, brute, seed);
}
```

```text
[main.cpp:L8] Assertion failed: fast == brute
  [2] 3 != 4
seed = 7
```

## 低水準 API

- `debug::debug_print(xs...)` は、値だけを `, ` 区切りで、行番号も改行も付けずに出します。値の表示は `debug` と同じです。`debug::print_tuple(t, std::index_sequence<0, 1>{})` は、`t` の指定した要素を同じ形式で出します。
- `Initialize_DebugOutput()` は `debug::set_file("debug.txt")` と同じです。戻り値がないので、開けたか確かめたいときは `set_file` を直接呼びます。
- `debug_out` は現在の出力先を指す `std::ostream*`、`debug_outfile` は `set_file` が開く `std::ofstream` です。`Initialize_DebugOutput()` 以外は `LOCAL` のときにだけ存在するので、提出コードに残すなら `#ifdef LOCAL` で囲んでください。

## 計算量と注意

- 出力に使う時間は、表示する要素数と文字数にほぼ比例します。要素数 $n$ の容器や長い文字列でも、`max_elements` と `max_chars` を超える部分は走査しません。表や `debug_slice` も、表示する範囲だけを見ます。例外は、比較のために $O(n)$ かかる `debug_diff`・`debug_diff_first`・`debug_assert_eq` です（後の二つの「最初の差分まで」は、`char` 配列の長さを調べた後の比較です）。
- `debug` は名前空間名でもあるため、同じ名前の大域変数や関数とは衝突します。C++17 以上と、`__int128_t` が使える処理系（GCC・Clang の 64 bit 環境など）が必要です。
