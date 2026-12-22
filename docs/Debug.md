---
title: Debug
documentation_of: //Others/Debug.hpp
---

## 概要

式と値を `[L8] x = 7 | xs = [2, 4]` のように一行で出力する、デバッグ用のヘッダーです。`#define LOCAL` を `Debug.hpp` より前に置いたときだけ有効になり、提出時に `LOCAL` を定義しなければ、すべての `debug...(...)` が引数ごと消えます。配列・`pair`・`map` などを入れ子のまま表示でき、グリッド・グラフ・木・差分・表明・時間計測の専用マクロもあります。出力先の既定は `std::cout` です。答えを標準出力に出す問題では、`debug::set_output(std::cerr)` で出力先を分けてください。

## 使用例

`debug(a, b, ...)` は式と値を ` | ` で区切って一行に出します。`[L8]` は呼び出し位置の行番号です。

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

標準エラー出力へ出すと、答えと混ざりません。行番号が要らない例では `set_show_line(false)` を呼んでいます。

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

標準エラー出力に `ans = 6`、標準出力に `6` が出ます。

## 早見表

| 目的 | 書き方 |
| --- | --- |
| 式と値を出す | `debug(a, b, ...)` |
| 自作の構造体を読める形にする | 構造体の中に `DEBUG_FIELDS(メンバー, ...)` |
| 条件や回数で絞る | `debug_if(cond, ...)`、`debug_once(...)`、`debug_first(k, ...)`、`debug_every(k, ...)` |
| 関数の出入り、メッセージ、区切り線 | `debug_scope(...)`、`debug_msg(...)`、`debug_line()` |
| 時間を測る | `debug_time(名前)`、`debug_timer(名前)` |
| 2 次元配列、添字つきの配列 | `debug_grid(g)`、`debug_grid(g, r1, r2, c1, c2)`、`debug_index(a)`、`debug_slice(a, l, r)` |
| ビット、グラフ、木、連結成分 | `debug_bits(x, n)`、`debug_graph(g)`、`debug_tree(g)`、`debug_groups(uf)` |
| 二つの値の差を見る | `debug_diff(a, b)`、`debug_diff_first(a, b)` |
| 食い違ったら止める | `debug_assert(cond, ...)`、`debug_assert_eq(a, b, ...)` |
| 出力先と表示の設定 | `debug::set_output(os)`、`debug::set_file(path)`、`debug::set_...(...)` |
| 従来の API | `Initialize_DebugOutput()`、`debug::debug_print(...)`、`debug::print_tuple(...)`、`debug_out`、`debug_outfile` |

添字は $0$ 始まりで、区間は半開区間 $[l,r)$ です。

## 有効化と提出時の扱い

`LOCAL` は `Debug.hpp` を最初に読み込む `#include` より前に定義します（`default_includes.hpp` や `all_includes.hpp` 経由でも同じです）。コンパイラに `-DLOCAL` を渡してもかまいません。`LOCAL` なしで一度読み込むと、インクルードガードのため、同じファイルの後ろからは有効にできません。

提出時は `LOCAL` を定義しません。このときは次のようになります。

- `debug`、`debug_if`、`debug_grid` など、すべてのマクロが何もしない文になります。引数は評価されず、コンパイラにも渡らないので、デバッグ用にだけ存在する変数を書いても通ります。逆に、`debug(++cnt)` のような副作用は提出版では起きません。本処理に使わないでください。
- `DEBUG_FIELDS(...)` は消えます。
- `debug::set_output`、`debug::set_file` などの設定関数は何もしません（`set_file` は常に `false` を返します）。`Initialize_DebugOutput()` も何もせず、`debug.txt` は作られません。これらは提出コードに残して構いません。
- 標準ヘッダーを読み込まず、大域変数も持ちません。`std::vector` や `std::cerr` は自分で `#include` してください。`LOCAL` のときは、表示に必要な標準ヘッダーを `Debug.hpp` が読み込みます。

従来の低水準 API は、`Initialize_DebugOutput()` を除き、`LOCAL` のときにだけ存在します。`Initialize_DebugOutput()` は `LOCAL` がなくても何もしない関数として呼べるので、そのまま残せます。ほかを提出コードに残すなら `#ifdef LOCAL` で囲んでください。

```cpp
namespace debug {
template <class... Ts> void debug_print(const Ts&... xs);
template <class Tuple, std::size_t... Is>
void print_tuple(const Tuple& t, std::index_sequence<Is...>);
}
inline void Initialize_DebugOutput();
```

- `debug_print(xs...)` は値だけを `, ` 区切りで、行番号も改行も付けずに出します。値の表示は `debug` と同じです。
- `print_tuple(t, std::index_sequence<0, 1>{})` は、`t` の指定した要素を同じ形式で出します。
- `Initialize_DebugOutput()` は `debug::set_file("debug.txt")` と同じです。開けなかったときは出力先が変わらず、戻り値もないので失敗に気づけません。確かめたいときは `set_file` を直接呼びます。
- `debug_out` は現在の出力先を指す `std::ostream*`、`debug_outfile` は `set_file` が開く `std::ofstream` です。出力先の切り替えには `set_output`・`set_file` を使うと、提出コードに残せます。

## 出力先と設定

```cpp
namespace debug {
inline void set_output(std::ostream& os);
inline bool set_file(const std::string& path);
}
```

- `set_output` は出力先を `os` に切り替えます。既定は `std::cout` です。参照を保持するだけなので、`os` は出力が終わるまで生かしておきます。
- `set_file` は `path` のファイルを新しく開き（既存の内容は消えます）、出力先にして `true` を返します。開けなければ `false` を返し、出力先は変わりません。同じ `path` で呼び直すたびに、内容は空に戻ります。このファイルには、`set_color(true)` でも色が付きません。
- ファイルへの出力はバッファされるので、時間超過などで強制終了されると、末尾が書き込まれないことがあります。

```cpp
if (!debug::set_file("debug.txt")) debug::set_output(std::cerr);
```

| 関数 | 既定値 | 内容 |
| --- | --- | --- |
| `set_show_line(bool)` | `true` | 先頭に行番号 `[L8]` を付ける |
| `set_show_file(bool)` | `false` | ファイル名（ディレクトリは除く）を付ける |
| `set_show_function(bool)` | `false` | 関数名を付ける |
| `set_color(bool)` | `false` | ANSI エスケープで色を付ける |
| `set_precision(int)` | `12` | 浮動小数点数の有効桁数。$1$ 以上 $100$ 以下に丸める |
| `set_symbolic(bool)` | `true` | `1000390039` を `INF`、`1000000039000000039` を `LLINF` と表示する |
| `set_expand_adapters(bool)` | `false` | `stack`・`queue`・`priority_queue` の中身を展開する |
| `set_max_elements(size_t)` | `64` | 表示する要素数の上限 |
| `set_max_chars(size_t)` | `16384` | 一回の出力の最大バイト数 |
| `set_max_depth(size_t)` | `12` | 入れ子の深さの上限 |
| `set_width(size_t)` | `120` | 複数の引数を折り返す幅（バイト数の目安）。$0$ なら折り返さない |

先頭の位置表示には、`show_line`・`show_file`・`show_function` のうち真のものだけが入り、`[main.cpp:L8 main]` の形になります。すべて偽なら位置表示は付きません。上限の働きは「表示の上限」を参照してください。

## `debug(...)` の書式

- 引数ごとに `式 = 値` を作り、` | ` でつないで一行にします。式は書いたとおりの文字列です（`std::min(i, x) = 3`）。引数なしの `debug()` は位置表示だけを出すので、通過の確認に使えます。
- 引数は一度だけ評価されます。値は参照で受け取り、コピーも変更もしません。
- 一行が `width`（既定 $120$）バイトを超えると、超えた引数の手前で改行し、2 文字字下げします。数えるのは色コードを除いた出力のバイト数で、日本語の文字数や表示幅とは一致しない目安です。複数行になる値（グリッドや木）は、他の引数と混ぜず単独で出してください。
- 式は、括弧・波括弧・角括弧・文字列や文字のリテラルの外にあるカンマで分けます。テンプレート引数のカンマは見分けられないため、分けた数が引数の数と合わないときは、式全体を一つの見出しにして、値を `, ` で並べます。式を `( )` で囲めば、個別に表示できます。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <utility>

int main() {
    int x = 5;
    debug(std::pair<int, int>{x, 6}, x);
    debug((std::pair<int, int>{x, 6}), x);
}
```

```text
[L7] std::pair<int, int>{x, 6}, x = (5, 6), 5
[L8] (std::pair<int, int>{x, 6}) = (5, 6) | x = 5
```

## 表示できる型

| 種類 | 表示 |
| --- | --- |
| 整数、`bool` | `7`、`-3`、`true`、`false` |
| `char` | `'x'`（改行・タブ・制御文字は `'\n'` のようにエスケープ） |
| 浮動小数点数 | 有効 $12$ 桁（`set_precision`）。`3.0` は `3`、`1.0 / 3` は `0.333333333333` |
| `std::string`、`std::string_view`、`const char*`、`char` の配列 | `"a\"b"`（引用符・`\`・制御文字はエスケープ。`const char*` と `char` の配列は `\0` の手前まで） |
| `begin()` と `end()` を持つ型（`vector`、`array`、`deque`、`list`、C 配列など） | `[1, 2, 3]` |
| `set`、`multiset`、`unordered_set` | `{1, 2}` |
| `map`、`unordered_map` | `{"k": [1, 2]}` |
| `pair`、`tuple` | `(1, 'x')` |
| `optional`、`variant` | `optional(5)`、`nullopt`、`variant<0>(3)` |
| `bitset<N>` | `00000101`（上位ビットから $N$ 文字） |
| enum | 基底の整数値 |
| ポインタ | アドレス（`nullptr` は `nullptr`） |
| `operator<<` を持つ型 | その出力 |
| 上のどれでもない型 | `<unprintable>` |

入れ子は自由で、深さの上限は `max_depth` です。`unordered_set` や `unordered_map` の並びは処理系しだいです。

### 自作の構造体

構造体の中に `DEBUG_FIELDS(メンバー, ...)` を書くと、`{from = 0, to = 1}` の形で表示されます。`class` では `public:` の位置に書きます。末尾の `;` は不要です。`operator<<` や `begin()`・`end()` があっても、こちらが優先されます。提出時は消えます。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <map>
#include <optional>
#include <string>
#include <vector>

struct Edge {
    int from, to;
    DEBUG_FIELDS(from, to)
};

int main() {
    debug::set_show_line(false);
    std::string s = "a\"b";
    std::pair<int, char> p{1, 'x'};
    std::map<std::string, std::vector<int>> m{ {"k", {1, 2} } };
    std::optional<int> none;
    std::vector<Edge> es{ {0, 1}, {1, 2} };
    debug(s, p, m, none);
    debug(es);
}
```

```text
s = "a\"b" | p = (1, 'x') | m = {"k": [1, 2]} | none = nullopt
es = [{from = 0, to = 1}, {from = 1, to = 2}]
```

### INF・128 bit・modint

- 整数の絶対値が `1000390039` か `1000000039000000039` のとき、`INF`・`LLINF`（負なら `-INF`・`-LLINF`）と表示します。[macros](https://mkr33m.github.io/mkreem_library/Others/macros.hpp.html) の `INF`・`LLINF` と同じ値です。型は問わず、容器の要素にも働きます。値そのものを見たいときは `debug::set_symbolic(false)` にします。
- `__int128_t` と `__uint128_t`（`unsigned __int128`）は、`Debug.hpp` が自分で十進数にして表示します。[INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) は不要で、`#include` の前後も問いません。`std::cin`・`std::cout` で読み書きしたいときだけ INT128 を使います。INT128 が `cin`・`cout` 用に提供するのは、符号付き `__int128_t` の `operator>>`・`operator<<` だけです。`__uint128_t` 用はありません。
- ACL の `modint`（`modint998244353`、`static_modint<m>`、`dynamic_modint<id>` など）は、`val()` の値を表示します。自作の型 `T` も、`T::mod()` で呼べる `mod()` があり、`const T` のオブジェクトで呼べる `val()` が整数型の値を返すなら、同じように表示されます。
- `tests/verify/debug/many_aplusb_128bit.test.cpp` は、`debug::set_symbolic(false)` にしたうえで `debug::debug_print(a + b)` を使い、128 bit の和を出力する Verify 用のテストです。答えそのものを出すときは `INF` への置き換えを止めてください。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <atcoder/modint>
#include <vector>
#include "Others/macros.hpp"

int main() {
    debug::set_show_line(false);
    std::vector<long long> dist{0, 5, LLINF, -LLINF};
    std::vector<atcoder::modint998244353> a{-1, 0, 1};
    debug(dist, a);
    debug::set_symbolic(false);
    debug(dist);
    __int128_t big = (__int128_t)1 << 100;
    __uint128_t top = ~(__uint128_t)0;
    debug(big, top);
}
```

```text
dist = [0, 5, LLINF, -LLINF] | a = [998244352, 0, 1]
dist = [0, 5, 1000000039000000039, -1000000039000000039]
big = 1267650600228229401496703205376 | top = 340282366920938463463374607431768211455
```

### stack・queue・priority_queue

通常は大きさと端の要素だけを出します。`set_expand_adapters(true)` にすると中身を並べます。次は、`41`、`43`、`47` をこの順に `push` した `std::queue<int>`、`std::stack<int>`、`std::priority_queue<int>` の表示です。

| 型 | 通常 | 展開 |
| --- | --- | --- |
| `queue` | `queue(size=3, front=41, back=47)` | `queue[41, 43, 47]`（先頭から） |
| `stack` | `stack(size=3, top=47)` | `stack[47, 43, 41]`（上から） |
| `priority_queue` | `priority_queue(size=3, top=47)` | `priority_queue[47, 43, 41]`（取り出す順） |

どちらも元のキューを変更せず、全体のコピーもしません。通常は端の要素だけを出すので、キューの大きさによりません。展開では、要素数を $n$、`max_elements` を $m$、表示する個数を $k=\min(n,m)$ とし、要素一つの表示を $O(1)$ とすると、`stack`・`queue` が $O(k)$、`priority_queue` が $O(k\log(k+1))$ です。

展開で $n>m$ のとき、`stack`・`queue` はほかの容器と同じく先頭と末尾を残し、途中を `...` にします。`priority_queue` は取り出す順の先頭 $k$ 件だけを出し、末尾は出しません。いずれも `(size=N)` が付きます。たとえば `set_max_elements(2)` で $1$ から $5$ を入れた `priority_queue<int>` は `priority_queue[5, 4, ...] (size=5)` です。優先度が同じ要素どうしの順は、実際に `pop` を繰り返した順と一致するとは限りません。

### 表示の上限

| 設定（既定値） | 超えたときの表示 |
| --- | --- |
| `max_elements`（$64$） | 要素数が分かる双方向の列は先頭と末尾を半分ずつ残して途中を `...` にし、`(size=N)` を付ける。ほかの表示は先頭から `max_elements` 件で、残りは `...` |
| `max_chars`（$16384$） | 位置表示を含む一回の出力を切り詰め、末尾の 3 文字を `...` にする |
| `max_depth`（$12$） | 最上位を深さ $0$ として、この深さ以上の入れ子を `...` にする |

`set_max_elements(4)` で $0$ から $9$ の `vector` を出すと、`[0, 1, ..., 8, 9] (size=10)` になります。先頭と末尾を残せるのは、要素数が分かり、双方向に進める列（`vector`・`array`・`deque`・`list`・`set`・`map`・C 配列など）と、`stack`・`queue` の展開です。`unordered_set` や `forward_list` のように前方向にしか進めない型、要素数が分からない型、`priority_queue` の展開は、先頭の分だけを出します。`(size=N)` は要素数が分かる型だけに付きます。グリッドの行と列、グラフ・木の頂点と辺、`debug_index`・`debug_slice` の件数、`debug_diff` の差分の件数、`debug_bits` の `set` の個数にも、同じ `max_elements` が使われます。途中の要素は走査しないので、巨大な容器を渡しても、時間は表示する要素数ぐらいで済みます。

`max_chars` はバイト数で数え、位置表示と色コードを含み、末尾の改行は含みません。日本語の文字数や表示幅とは一致せず、複数バイトの文字は切り詰めで途中が切れることもあります。

## 専用の表示

| 書き方 | 渡せるもの | 表示 |
| --- | --- | --- |
| `debug_grid(g)` | `vector<vector<T>>`、`vector<string>`、`array` などの 2 次元配列、[Grid](https://mkr33m.github.io/mkreem_library/String/Grid.hpp.html)、[Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) | 行と列の番号つきの表。`Grid`・`Matrix` は先頭に `2x2` のように縦×横を付ける |
| `debug_grid(g, r1, r2, c1, c2)` | 同上 | 行 $[r_1,r_2)$、列 $[c_1,c_2)$ だけの表 |
| `debug_index(a)` | 添字で読める配列（`vector`、`array`、`string`、[Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) など） | `[0: 10, 1: 20, 2: 30]` |
| `debug_slice(a, l, r)` | 同上 | 区間 $[l,r)$ だけを `[1: 20, 2: 30]` の形で |
| `debug_bits(x)`、`debug_bits(x, n)` | 整数、`std::bitset<N>` | 下位 $n$ ビット（既定は型の全ビット）を `0b00000101 (popcount=2, set=[0, 2])` の形で。`set` は立っているビットの番号 |
| `debug_graph(g)`、`debug_graph(g, weighted, ids)` | [Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html)、`vector<vector<int>>`、`vector<vector<pair<int, T>>>` | 頂点ごとの隣接リスト `0 -> 1(5), 2(3)`。`weighted`（既定は真）が偽なら重みを省く。`ids` が真なら、`Graph` の辺ごとに番号 `#id` を付ける |
| `debug_tree(g)`、`debug_tree(g, root)` | [Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html)、`Graph`、隣接リスト | `root` から辿った木を、深さごとに字下げして表示。`Tree` は `get_root()` が根で、ほかは既定で $0$ |
| `debug_tree(seg)` | `Segtree` | 各節点の区間 $[l,r)$ と、その区間積 `prod(l, r)`。根から葉まで段ごとに一行 |
| `debug_groups(uf)` | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html)（`groups()` を持つ型） | 連結成分 `[[0, 2], [1, 3]]` |

- 見出しは引数全体の文字列です（`g, 1, 3, 0, 2 = `）。
- 範囲外は切り詰め、エラーにはなりません。負の $l$・$r_1$・$c_1$ は $0$ に、長さを超えた $r$・$r_2$・$c_2$ は長さにします。空になる区間は `[]` です。
- `debug_bits` の $n$ は $0$ から型の幅までに丸めます。負の整数は 2 の補数のビットで表示します。
- `debug_tree` は、閉路や多重辺があっても、根から辿れた頂点を一度ずつ出します。辿れない頂点は出ません。`debug_graph` はすべての頂点を出します。
- `debug_groups` は、経路圧縮で内部を書き換える `groups()` を、渡された `UnionFind` のコピーに対して呼びます。元は変わりませんが、$O(n\,\alpha(n))$ 時間と $O(n)$ の追加メモリがかかります。
- `debug_tree(seg)` は節点ごとに `prod` を呼ぶので、一区間あたり $O(\log n)$ です。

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

`vector<vector<T>>` などを `debug_grid` で出すと、一行目の `=` の後ろに空白が一つ付きます（例では省いています）。`Grid` と `Matrix` は、その位置に `2x2` が入ります。

木、グラフ、`UnionFind` の例です。木とグラフは見出しの後ろから始まります。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include "DataStructure/UnionFind.hpp"
#include "Graph/Tree.hpp"

int main() {
    Tree<int> t(3);
    t.add_edge(0, 1);
    t.add_edge(1, 2);
    debug_tree(t);
    debug_graph(t, false);

    UnionFind uf(4);
    uf.merge(0, 2);
    uf.merge(1, 3);
    debug_groups(uf);
    debug(uf);
}
```

```text
[L10] t = 0
  1
    2
[L11] t, false = 0 -> 1
1 -> 0, 2
2 -> 1
[L16] uf = [[0, 2], [1, 3]]
[L17] uf = UnionFind(components=2)
```

`Segtree` に和を演算とする $1,2,3,4$ を入れ、`set_show_line(false)` にして `debug_tree(seg)` を呼ぶと、次のようになります。同じ段の区間は ` | ` でつなぎます。

```text
seg = [0, 4) = 10
[0, 2) = 3 | [2, 4) = 7
[0, 1) = 1 | [1, 2) = 2 | [2, 3) = 3 | [3, 4) = 4
```

### 自作ライブラリの表示

`debug(x)` に自作ライブラリを渡したときの表示です。`Debug.hpp` はこれらのヘッダーを読み込まず、公開メンバー（`height()`、`prod()` など）があるかどうかで判別します。そのため、`#include` の順序は問いません。同じメンバーを持つ自作の型も、同じように表示されます。

| 型 | 表示 |
| --- | --- |
| `Grid`、`Matrix` | `2x2` と表（`debug_grid` と同じ） |
| `Segtree` | `Segtree(size=4, all_prod=10, leaves=[0: 1, 1: 2, 2: 3, 3: 4])` |
| `Graph` | 隣接リスト。重みは `is_weighted` が真のときだけ |
| `Tree` | `get_root()` を根とする木 |
| `UnionFind` | `UnionFind(components=2)`。連結成分の数だけで、コピーはしない |
| [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) | `AhoCorasick(states=3, ids=1)` と、状態ごとの `fail`・`count`・遷移先 |
| [RollingHash](https://mkr33m.github.io/mkreem_library/String/RollingHash.hpp.html) | `RollingHash(size=長さ, hash=all_hash() の値)` |

## 条件・回数・スコープ・計測

| 書き方 | 出力するとき | 補足 |
| --- | --- | --- |
| `debug_if(cond, ...)` | `cond` が真のとき | `cond` は毎回評価し、続く引数は出力するときだけ評価する |
| `debug_once(...)` | その行を最初に通ったとき | 一度だけ |
| `debug_first(k, ...)` | その行を通った最初の $k$ 回 | $k\le 0$ なら出さない |
| `debug_every(k, ...)` | その行を通った $k$ 回目、$2k$ 回目、... | $k\le 0$ なら出さない |
| `debug_scope(...)` | 入ったときに `関数名(引数)` を出す | ブロックを抜けるまで、内側の出力を 2 文字ずつ字下げする。ブロック内の宣言として書く |
| `debug_msg(...)` | 引数をつなげて出す | 文字列はそのまま、ほかは `debug` と同じ表示 |
| `debug_line()` | `-` を 40 個並べた線を出す | 区切りに使う |
| `debug_time(名前)` | 直前の `debug_time` からの経過時間 `名前: 12.5 ms` を出す | 最初の呼び出しは起点で、ほぼ $0$ ms。名前を省くと `elapsed` |
| `debug_timer(名前)` | ブロックを抜けるとき、宣言からの経過時間を出す | ブロック内の宣言として書く |

- `debug_once`・`debug_first`・`debug_every` の回数は、マクロを書いた位置ごと、スレッドごとに数えます。再帰や別の呼び出しをまたいでも、同じ位置のカウンターは共有されます。`k` は毎回評価されます。
- 時間の値は実行ごとに変わります。
- ループの中では、`debug_first`・`debug_every`・`debug_if` で出力を絞ってください。

```cpp
#define LOCAL
#include "Others/Debug.hpp"

int main() {
    for (int i = 1; i <= 6; i++) {
        debug_if(i % 3 == 0, i);
        debug_first(2, i);
        debug_every(2, i);
    }
}
```

```text
[L7] i = 1
[L7] i = 2
[L8] i = 2
[L6] i = 3
[L8] i = 4
[L6] i = 6
[L8] i = 6
```

再帰では `debug_scope` で呼び出しの深さが見えます。`debug_msg` の行も、スコープの内側として字下げされます。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <vector>

std::vector<std::vector<int>> g{ {1, 2}, {0}, {0} };

void dfs(int v, int p) {
    debug_scope(v, p);
    if (g[v].size() == 1) debug_msg("leaf ", v);
    for (int u : g[v]) {
        if (u != p) dfs(u, v);
    }
}

int main() {
    dfs(0, -1);
}
```

```text
[L8] dfs(v = 0, p = -1)
[L8]   dfs(v = 1, p = 0)
[L9]     leaf 1
[L8]   dfs(v = 2, p = 0)
[L9]     leaf 2
```

## 差分と表明

| 書き方 | 一致のとき | 食い違うとき | 使いどころ |
| --- | --- | --- | --- |
| `debug_diff(a, b)` | 何も出さない | すべての差分（`max_elements` 件まで）と件数を出して続行する | 食い違いの場所を全部見たい |
| `debug_diff_first(a, b)` | 何も出さない | 最初の差分だけを出して続行する | 差が多すぎるとき、最初の一件だけ見たい |
| `debug_assert(cond, ...)` | 何もしない | `Assertion failed: cond` と、続く引数の値を出して `abort` する | 不変条件が破れたら止めたい |
| `debug_assert_eq(a, b, ...)` | 何もしない | `Assertion failed: a == b`、最初の差分、続く引数の値を出して `abort` する | 解と愚直解のずれで止めたい |

- 比較は要素ごとです。差分は `[添字] 左 != 右` の形で、長さが違えば `length mismatch: 2 != 3` と出ます。`debug_diff` は最後に `2 differences` のような件数を付けます。`first` 系と `debug_assert_eq` は、最初の差分で打ち切ります。
- 列（`vector`・`array`・`string` など）は添字つきで 1 要素ずつ、符号の違う整数どうしは値で比べます（`-1` と `4294967295u` は異なります）。文字列リテラルと `char` の配列は、`\0` を除いた文字列として比べます。`set`・`map`・`pair`・構造体は全体を `==` で比べ、違えば両方を出します。要素は `==` で比べられる型にします。浮動小数点数は誤差を許さず、`==` で比べます。
- `debug_assert` と `debug_assert_eq` は、失敗すると出力を書き出して `std::abort()` で異常終了します。`assert` と違って `NDEBUG` でも消えず、`LOCAL` がなければ消えます。失敗時の位置表示には常にファイル名が付き、`[main.cpp:L8]` の形になります。出力先は `debug` と同じです。
- 続く引数（`...`）は、失敗したときだけ評価され、`名前 = 値` の形で出ます。`a`・`b`・`cond` は一度だけ評価されます。
- 引数の区切りは括弧の外のカンマです。`std::vector<int>{1, 2}` のようにカンマを含む式は、`( )` で囲みます。

```cpp
#define LOCAL
#include "Others/Debug.hpp"
#include <vector>

int main() {
    std::vector<std::vector<int>> got{ {1, 2}, {3, 4} };
    auto want = got;
    want[1][0] = 9;
    want[1].push_back(5);
    debug_diff(got, want);
    debug_diff_first(got, want);
}
```

```text
[L10] got vs want
  [1][0] 3 != 9
  [1][2] length mismatch: 2 != 3
2 differences
[L11] got vs want
  [1][0] 3 != 9
```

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

## 計算量と注意

- 出力に使う時間は、表示する要素数と文字数にほぼ比例します。要素数 $n$ の容器でも、`max_elements` と `max_chars` を超える部分は走査しません。
- 例外は次のとおりです。`debug_diff`・`debug_diff_first`・`debug_assert_eq` は比較のため $O(n)$ です（打ち切る系は最初の差分まで）。`debug_tree(g)` は、訪問済みの頂点へ戻る辺も調べます。時間は、訪問済みの判定にハッシュ集合を使うため平均 $O(\text{訪問した頂点数}+\text{調べた辺数}+\text{出力長})$、追加領域は出力を除いて $O(\text{訪問した頂点数})$ です。`Tree` を `debug` で出すときも同じです。`debug_groups`、`debug_tree(seg)`、アダプタの展開の計算量は、それぞれの節に書きました。
- 引数は一度だけ評価されます。副作用のある式は、`LOCAL` の有無で動作が変わるので渡さないでください。
- `debug` は名前空間名でもあるため、同じ名前の大域変数や関数とは衝突します。
- `set_output` に渡した出力先は、使い終わるまで生かしておいてください。
- C++17 以上と、`__int128_t` が使える処理系（GCC・Clang の 64 bit 環境など）が必要です。
