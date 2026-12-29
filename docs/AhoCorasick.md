---
title: AhoCorasick
documentation_of: //String/AhoCorasick.hpp
---

## 概要

複数のパターンを登録し、本文中の出現を一度の走査で数えたり列挙したりします。目的ごとに次を使います。

| 目的 | 使うもの |
| --- | --- |
| 出現の有無・個数 | `add` と `build` の後に `contains`、`count`、`count_each`、`count_distinct` |
| 出現位置 | `find_first`、`find_all`、`for_each_match` |
| 状態を自分で進める DP | `step`、`move`、`to` と `get_cnt`、`forbidden_states` |
| 禁止パターンを避ける長さ $n$ の列の個数 | `transition_matrix`（[Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) に渡せます） |
| 全パターンを部分文字列に含む長さ $n$ の列の個数 | `count_containing_all`（残る語が少ないとき） |
| Trie の親、失敗リンク、各登録の終端だけ | 静的関数 `build_links`（`build` も遷移表も不要） |
| 失敗木の部分木を使う処理 | `failure_tree`、`subtree_range` |

文字種が大きいときは [SparseAhoCorasick](https://mkr33m.github.io/mkreem_library/String/SparseAhoCorasick.hpp.html)、パターンの追加・削除は [DynamicAhoCorasick](https://mkr33m.github.io/mkreem_library/String/DynamicAhoCorasick.hpp.html)、登録ごとの重みは [WeightedAhoCorasick](https://mkr33m.github.io/mkreem_library/String/WeightedAhoCorasick.hpp.html) を使います。`build_links`、`count_containing_all`、`safe_transitions`、`transition_matrix` はこの密版（`AhoCorasick`）だけにあります。

## 使用例

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/AhoCorasick.hpp"

int main() {
    AhoCorasick<26, 'a'> ac(std::vector<std::string>{"he", "she", "hers"});
    const std::string text = "ushers";
    for (auto [l, r, id] : ac.find_all(text))
        std::cout << id << ": [" << l << ", " << r << ")\n";
    auto each = ac.count_each(text);
    std::cout << each[0] << ' ' << each[1] << ' ' << each[2] << '\n';
    int v = ac.move(0, "she");
    std::cout << ac.get_cnt(v) << ' ' << ac.is_accept(v) << '\n';
    for (int id : ac.match_ids(v)) std::cout << "id " << id << '\n';
}
```

結果（ID は `he`=0、`she`=1、`hers`=2）です。

```text
1: [1, 4)
0: [2, 4)
2: [2, 6)
1 1 1
2 1
id 1
id 0
```

### 状態を直接進める（従来の書き方）

```cpp
AhoCorasick<26, 'a', true> ac(2);
ac.add("he", 0);
ac.add("she", 1);
ac.build();
int state = 0;
for (char c : std::string("she")) state = ac.to(state, c - 'a');
int count = ac.get_cnt(state);           // 2。"she" と "he"
const auto& ids = ac.get_idxes(state);   // {1, 0}
```

### 禁止パターンを避ける数え上げ

`"aa"` を含まない長さ $3$ の `a`/`b` 列を数えます。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "Math/Matrix.hpp"
#include "String/AhoCorasick.hpp"

int main() {
    AhoCorasick<2, 'a'> ac(std::vector<std::string>{"aa"});
    Mat<long long> a(ac.transition_matrix());
    long long total = 0;
    for (long long x : a.pow(3).row(0)) total += x;
    std::cout << total << '\n';
}
```

結果は `5`（`aba`、`abb`、`bab`、`bba`、`bbb`）です。

空パターンを登録した辞書では、`transition_matrix()` は空行列になります。このとき `row(0)` は呼ばず、答えは $0$ とします。

### 全パターンを含む列の数え上げ

`n` 個の文字列と長さ `length` を読み、`a`/`b` からなる長さ `length` の列のうち、全ての文字列を部分文字列に含むものの個数を $998244353$ で割った余りで出力します。

```cpp
#include <iostream>
#include "String/AhoCorasick.hpp"

int main() {
    int n, length;
    std::cin >> n >> length;
    AhoCorasick<2, 'a'> ac(n);
    ac.read();
    std::cout << ac.count_containing_all(length) << '\n';
}
```

この例は既定の `cin` で動きます。`INPUT_FASTIO` を使う場合は、`n` と `length` も `INT(n, length);` のように [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) のマクロで読み、`cin` と混ぜないでください。

入力が次のとき、

```text
2 4
ab
ba
```

結果は `8` です。長さ $4$ の $16$ 通りのうち、`ab` を含まないものが $5$ 通り、`ba` を含まないものが $5$ 通り、どちらも含まないもの（`aaaa`、`bbbb`）が $2$ 通りなので、$16-5-5+2=8$ です。

### Trie と失敗リンクだけを求める

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/AhoCorasick.hpp"

void show(const std::vector<int>& a) {
    for (std::size_t i = 0; i < a.size(); ++i) std::cout << (i ? " " : "") << a[i];
    std::cout << '\n';
}

int main() {
    auto links = AhoCorasick<26, 'a'>::build_links(
        std::vector<std::string>{"abc", "", "bc", "abc"});
    show(links.parent);
    show(links.fail);
    show(links.terminal);
}
```

頂点は根 $0$、`a`=1、`ab`=2、`abc`=3、`b`=4、`bc`=5 の順にできます。結果です。

```text
-1 0 1 2 0 4
0 0 4 5 0 0
3 0 5 3
```

## 記号

| 記号 | 意味 |
| --- | --- |
| $V$ | 状態数 `size()`。根を含む。`build_links` では返す `parent` の長さ |
| $L$ | 登録文字列の長さの合計 |
| $A$ | 登録回数（`add` の呼び出し回数。`build_links` では `patterns.size()`） |
| $M$ | ID の枠数 `id_count()`。$A$ とは別 |
| $N$ | 本文の長さ |
| $K$ | `store_matches=true` で保持する一致リストの全要素数 |
| $D$ | 最長の登録文字列の長さ |
| $B$ | 子を $2$ 個以上持つ Trie の頂点（分岐点）の数 |

`count_containing_all` の計算量で使う $k$（残る語の数。$K$ とは別）と $J$（重なりの総数）は、その項で定義します。

以下の時間は、`Mapper` の呼び出しと `aggregate` のモノイド演算が $O(1)$ という仮定での値です。

## テンプレート引数と文字の変換

```cpp
template <int siz, int base, bool store_matches = false,
          class Mapper = aho_corasick_detail::Offset<siz, base>>
struct AhoCorasick;
```

`siz` は正の文字種数です。パターンや本文の各要素 `x` は `Mapper` で文字番号 $0\le c<\mathrm{siz}$ に変換されます。

- 既定の `Mapper` は $x-\mathrm{base}$ を返します。`char` は `base` が $0$ 以上なら符号なしバイト（$0$〜$255$）として扱います。`AhoCorasick<256, 0>` で任意のバイト列を扱えます。
- `base` が負のときは符号付きの値をそのまま使います。符号なし整数で $2^{31}$ 以上の値は範囲外です。
- 本文・パターンには `std::string`、`std::string_view`、文字列リテラル、および `std::vector<int>` などの整数列を渡せます。文字列型は `std::string_view` として読みます。`'\0'` を含むバイト列は `std::string` か `std::string_view` で渡します。
- 範囲外の要素は、登録時には `std::out_of_range` を投げます（途中まで作られた状態は残ります）。検索時（`step`、`move`、`count` など）には根へ戻ります。
- `Mapper` に自作の関数オブジェクトを渡せます。範囲外は $-1$ などを返します。

```cpp
auto encode = [](char c) { return (c == 'B' || c == 'b') ? 1 : 0; };
AhoCorasick<2, 0, false, decltype(encode)> ac(0, encode);
ac.add("aB");
ac.build();
ac.count("Abab");  // 2
```

### 座標圧縮

大きな整数を使うときは `AhoCorasickAlphabet<T>` で圧縮します。`siz` は異なる値の個数以上にします。表にない値は $-1$ で、登録時は例外、検索時は根に戻ります。疎な遷移で足りるときは `SparseAhoCorasick` が簡単です。

```cpp
#include <iostream>
#include <vector>
#include "String/AhoCorasick.hpp"

int main() {
    using Seq = std::vector<long long>;
    AhoCorasickAlphabet<long long> alpha({5, 1000000000000LL, 5});  // 2 種類
    AhoCorasick<2, 0, false, AhoCorasickAlphabet<long long>> ac(
        std::vector<Seq>{Seq{1000000000000LL, 5}, Seq{5}}, alpha);
    Seq text{5, 1000000000000LL, 5, 7};
    std::cout << alpha.size() << ' ' << ac.count(text) << '\n';
}
```

結果は `2 3` です（`7` は表にないので根に戻る）。`alpha.size()` は重複を除いた個数、`alpha(x)` は番号か $-1$ を返します。

元の要素数を $P$、異なる値の個数を $Q$ とすると、前処理は $O(P\log(P+2))$ です。文字の変換は 1 回ごとに $O(\log(Q+2))$ かかるので、登録や走査の文字数にこの係数が掛かります。

## 構築

| 操作 | 内容 |
| --- | --- |
| `AhoCorasick(M = 0, mapper = Mapper())` | $M$ 個の ID 枠と根を作る。$M<0$ は `std::invalid_argument` |
| `AhoCorasick(patterns, mapper = Mapper())` | `std::vector<S>` の各要素を ID $0,1,\dots$ で登録し `build` まで行う |
| `add(s, id)` | ID `id` で `s` を登録する。$0\le id<$ `INT_MAX`。$M$ 以上なら枠を広げる |
| `add(s)` | 最小の未使用 ID で登録し、その ID を返す |
| `read()` | 標準入力から空白区切りで $M$ 個を読み、ID $0,1,\dots$ で登録して `build` まで行う。読み取りは [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定に連動し、既定は `cin`、`INPUT_FASTIO` なら `input::io` |
| `build()` | 失敗リンクと遷移を完成させる。一度だけ |
| `reserve_nodes(n)` | 状態数 $n$ 分の領域を確保 |

登録は `build` の前、検索は後に行います。`build` 前の `to` は Trie の辺（なければ $-1$）、`get_cnt` は直接登録された件数を返します。`add` の ID の扱いは次のとおりです。

- 自動採番は、明示 ID を含めて使われていない最小の ID です。
- 同じ ID を複数回登録すると、`getID` は最後の登録の終端を返します。`count_each` などの集計は全登録分を合算します。ID の重複は想定した使い方でなければ避けます。
- 同じ文字列を異なる ID で登録でき、それぞれ別の一致として数えます。
- 空文字列は根を終端にします。全状態の `get_cnt` に $1$ が加わり、長さ $N$ の本文では $N+1$ 箇所で一致します。
- 状態数 $V$、ID の枠数 $M$、登録数 $A$ はいずれも `INT_MAX` 以下です。超える登録や、`INT_MAX` 以上の明示 ID は `std::length_error` です。

計算量: コンストラクタ $O(M+\mathrm{siz})$。`add` 全体は $O(L+\mathrm{siz}\,V+A+M)$。`build` は $O(\mathrm{siz}\,V)$ で、`store_matches=true` なら一致リストの複製に $O(K)$ が加わります。保持する領域は $O(M+A+\mathrm{siz}\,V+K)$ です。$O(\mathrm{siz}\,V)$ の遷移表が不要で Trie と失敗リンクだけ欲しいときは、`build_links` を使います。

## 状態の操作

状態番号 $v$ は $0\le v<V$ で、根が $0$ です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `size()` | 状態数 $V$ | $O(1)$ |
| `id_count()` | ID の枠数 $M$ | $O(1)$ |
| `getID(id)` | `id` の最後の登録の終端状態。未登録は $-1$。$0\le id<M$ | $O(1)$ |
| `to(v, c)` | 文字番号 $c$（変換済み）で進んだ状態。$0\le c<\mathrm{siz}$ | $O(1)$ |
| `step(v, x)` | 元の文字 `x` で進んだ状態。範囲外なら根。`build` 後 | $O(1)$ |
| `move(v, s)` | `s` の各要素で `step` を繰り返した状態 | $O(\lvert s\rvert)$ |
| `failure_link(v)` | 失敗リンク。根は $0$ | $O(1)$ |
| `parent(v)`、`depth(v)` | Trie の親（根は $-1$）と深さ。初回に作表 | 初回 $O(\mathrm{siz}\,V)$、以後 $O(1)$ |
| `bfs_order()` | 根から始まる BFS 順（深さ昇順）への参照 | $O(1)$ |
| `reverse_bfs_order()` | その逆順のコピー。子から親、失敗リンク先の前に処理する順 | $O(V)$ |
| `failure_tree()` | `tree[u]` が失敗リンク先が $u$ の状態の一覧。根は含まない | $O(V)$ |
| `subtree_range(v)` | 失敗木の Euler Tour 上の半開区間 $[l,r)$。初回に作表 | 初回 $O(V)$、以後 $O(1)$ |

`subtree_range` の区間は状態番号ではなく Euler Tour 上の位置です。状態 $u$ の `subtree_range(u).first` が $[l,r)$ に入ることと、$u$ の文字列が $v$ の文字列を接尾辞に持つことは同値です。根は $[0,V)$ です。`to` に範囲外の文字番号を渡してはいけません。

## 一致の情報

状態 $v$ の文字列の接尾辞のうち、登録されたものを「$v$ の一致」と呼びます。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `get_cnt(v)` | $v$ の一致の件数（重複登録も別に数える）。`build` 前は直接登録分のみ | $O(1)$ |
| `terminal_count(v)` | $v$ 自体が終端として登録された回数 | $O(1)$ |
| `is_accept(v)` | `terminal_count(v) != 0`。$v$ 自体が登録文字列 | $O(1)$ |
| `has_match(v)` | `get_cnt(v) != 0`。接尾辞のどれかが登録文字列 | $O(1)$ |
| `get_idxes(v)` | 一致の ID 一覧への参照。`store_matches=false` なら常に空 | $O(1)$ |
| `output_link(v)` | 失敗リンクをたどって最初に見つかる、直接登録のある状態。なければ $-1$。$v$ 自身は含まない | 初回 $O(V+A)$、以後 $O(1)$ |
| `match_ids(v)` | $v$ の一致の ID を、$v$ 自身の登録順、次に短い方へ並べたリスト | 初回 $O(V+A)$ + $O(1+\text{件数})$ |
| `prepare_matches()` | 上記の列挙用の表を作る。呼ばなくても自動で作られる | 初回 $O(V+A)$ |

`is_accept` と `has_match` は異なります。`"he"` と `"sher"` を登録したとき、`move(0, "she")` で着く状態（`"she"`）は `"sher"` の真の接頭辞で終端ではないので `is_accept` は偽です。接尾辞 `"he"` が一致するので `has_match` は真です。

`store_matches=false`（既定）でも `match_ids`、`output_link`、検索系の列挙はすべて使えます。`get_idxes` は従来との互換のためで、`store_matches=true` では ID の一覧を状態ごとに複製して持つので、全要素数 $K$ の時間と領域がかかります。同じ文字列を大量に登録すると $K$ が非常に大きくなるので、通常は既定の `false` と `match_ids` を使います。

`store_matches=true` のとき、`get_idxes` と `match_ids` の並びは同じです（その状態自身の登録順、次に失敗リンク先の順）。

## 検索

`S` は本文（文字列、整数列）です。`find_all` と `for_each_match` には一致の件数に比例する時間が加わります。

| 操作 | 戻り値 | 時間 |
| --- | --- | --- |
| `contains(s)` | 一致が一つでもあるか。空パターンがあれば空の本文でも真 | $O(N)$ |
| `count(s)` | 全一致の総数（`long long`）。空パターンも数える | $O(N)$ |
| `count_each(s)` | 長さ $M$ の `vector<long long>`。ID ごとの出現数。同じ ID の全登録分を合算 | $O(N+V+A+M)$ |
| `count_distinct(s)` | 出現した ID の種類数 | $O(N+V+A+M)$ |
| `find_first(s)` | 最初の一致の `std::optional<Match>`。なければ `nullopt` | 初回 $O(V+A)$ + $O(N)$ |
| `find_all(s)` | 全一致の `vector<Match>` | 初回 $O(V+A)$ + $O(N+\text{件数})$ |
| `for_each_match(s, f)` | 全一致に `f(Match)` を呼ぶ | 同上 |

`Match{l, r, id}` は本文の半開区間 $[l,r)$ に ID `id` が一致したことを表します。列挙の順は、終了位置 $r$ の昇順、同じ $r$ では長い順（$l$ の昇順）、同じ文字列では登録順です。`find_first` はこの順で最初のものです。空パターンは $r=0,\dots,N$ の $N+1$ 箇所に $[r,r)$ として現れます。

`prepare_matches` の初回費用 $O(V+A)$ は同じ辞書について一度だけです。以後は列挙する件数に比例します。

### 長い本文の `count`、`count_each`、`count_distinct`

既定の `Mapper` で、本文が文字列（`std::string`、`std::string_view`、文字列リテラル）、$N\ge 1024$、かつ $D\le N/32$ のとき、この三つは本文を 8 等分し、8 本の走査を 1 文字ずつ交互に進めます。各区間の長さは $\lfloor N/8\rfloor$ で、余りの末尾は最後の区間の状態から続けて読みます。各区間では、開始位置の直前 $D$ 文字を読んで、一致の判定に必要な情報を復元します。各位置の一致は直前 $D$ 文字で決まるからです。範囲外の文字で `add` に失敗して長い接頭辞だけが残る場合もあるので、状態そのものが通常の走査と必ず同じになるとは限りません。追加で読むのは高々 $7D\le 7N/32$ 文字で、時間は $O(N)$ のままです。

集計は順序に依存しないので、戻り値は通常の走査と同じです。スレッドは使いません。`contains`、`find_*`、`for_each_match`、整数列の本文、自作 `Mapper` の場合は、先頭から 1 本で読みます。

## 状態ごとの集約

失敗リンクをたどって、各状態の一致に対して値を畳み込みます。結果はいずれも長さ $V$ の `vector` で、$O(V+A)$ 時間です。`build` 後に使います。

| 操作 | 内容 |
| --- | --- |
| `aggregate(weights, op, e)` | `weights` は長さ $M$（ID ごとの値）。$v$ の結果は、$v$ 自身の登録を登録順に `op` で畳み込み、次に失敗リンク先の結果を `op` で右から結ぶ。`op` は結合的で `e` が単位元。非可換でもよい |
| `longest_match()`、`shortest_match()` | 一致の最長、最短の長さ。一致がなければ $-1$ |
| `match_masks()` | 一致する ID の集合を、ID `i` をビット $i$ としたビット集合。$M\le64$ が必要で、超えると `std::length_error` |
| `forbidden_states()` | `has_match` と同じ。禁止パターンを避ける DP で使う |

## 禁止状態と行列

禁止パターン（登録文字列）を部分文字列として含まない列を数える DP のために、遷移表を作る関数があります。`siz` が小さい密な辞書専用です。

```cpp
struct SafeTransitions {
    std::vector<int> states, index;
    std::vector<std::array<int, siz>> next;
};
SafeTransitions safe_transitions() const;
template<class T = long long>
std::vector<std::vector<T>> transition_matrix(bool avoid = true) const;
```

- `safe_transitions()`: 禁止状態（`has_match` が真）を除いた状態を、元の番号の昇順に $0,1,\dots$ と振り直します。`states[k]` は圧縮番号 $k$ の元の状態、`index[v]` は元の状態 $v$ の圧縮番号（禁止なら $-1$）、`next[k][c]` は文字番号 $c$ で進んだ先の圧縮番号（禁止状態なら $-1$）です。空パターンがあると根も禁止で、`states` は空です。
- `transition_matrix<T>(avoid)`: 行が遷移元、列が遷移先の正方行列で、`a[v][u]` は $v$ から $u$ へ進める文字の個数です。`avoid=true`（既定）は `safe_transitions` の圧縮番号を使い、禁止状態へ向かう遷移を除きます。`avoid=false` は全 $V$ 状態を元の番号のまま使い、すべての遷移を数えます。根は行 $0$ です（空パターンで根が禁止のときは空行列）。`T` は `T(0)`、`T(1)`、`+=` を持つ型です。

`Mat<T> a(ac.transition_matrix<T>())` で [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) に直接渡せます。長さ $n$ の列の数は `a.pow(n).row(0)` の和です。ただし `avoid=true` で空パターンがあると行列は空なので、`row(0)` を呼ばず答えを $0$ とします。行列は $O(V^2)$ の領域を使うので $V$ が数百以下の場合向けです。時間は $O(\mathrm{siz}\,V+V^2)$ です。

## Trie と失敗リンクだけを求める

```cpp
struct Links { std::vector<int> parent, fail, terminal; };
template<class S>
static Links build_links(const std::vector<S>& patterns, Mapper mapper = Mapper());
```

`AhoCorasick<siz, base, store_matches, Mapper>::build_links(patterns, mapper)` は静的関数です。インスタンスも `build` も使わず、完全な遷移表も作らずに、Trie の親、失敗リンク、各登録の終端を返します。本文の走査や DP には使えないので、辞書の構造そのものが欲しいときの関数です。

- `patterns` の各要素は `std::string`、`std::string_view`、`std::vector<int>` などの列です。文字列型は `std::string_view` として読み、変換後の型が `.size()` を持つことが必要です。要素の添字が入力順です。`std::string_view` の列を渡すときは、呼び出しが終わるまで元の文字列を保持します。
- 文字の変換は他の関数と同じです。範囲外の文字は `std::out_of_range` を投げます。自作の `Mapper` は第 2 引数に渡します。
- `parent[v]` は Trie の親で、根は $-1$。`fail[v]` は失敗リンクで、根は $0$。`terminal[i]` は `patterns[i]` の終端の頂点です。空文字列は根 $0$、重複した文字列は同じ頂点になります。`parent` と `fail` の長さは $V$、`terminal` の長さは `patterns.size()` です。
- 頂点番号は、根を $0$ とし、`patterns` を先頭から読んで新しい辺ができた順に振ります。同じ順に `add` した `AhoCorasick` の状態番号と一致します。`parent[v] < v` ですが、`fail[v]` と $v$ の大小は決まっていません（上の例では `fail[2]` は $4$）。
- `patterns.size()` や頂点数が `INT_MAX` を超えると `std::length_error` です。

時間と領域（あらかじめ確保する分を含む）は $O(A+L+\mathrm{siz}\,B+1)$ です。子を $1$ 個までしか持たない頂点は辺を $1$ 本だけ持ち、長さ $\mathrm{siz}$ の配列を持つのは分岐点だけだからです。失敗リンクは、各登録の根から終端への経路で、失敗リンク先の深さが 1 文字ごとに高々 $1$ 増え、遷移に失敗するたびに減ることから、失敗遷移の合計が抑えられます。再帰は使わず、明示的なスタックに積むので、長い 1 本鎖でも呼び出しスタックは深くなりません。

## 全パターンを含む列の個数

```cpp
template<int Mod = 998244353>
int count_containing_all(int length) const;
```

`build` 後に、登録した全ての文字列を部分文字列に持つ、長さ `length` の文字番号列（各文字は $0\le c<\mathrm{siz}$）の個数を $\bmod\ \mathrm{Mod}$ で返します。戻り値は $0$ 以上 $\mathrm{Mod}$ 未満の `int` です。`build_links` と違い、通常の `add` と `build` を済ませたインスタンスが必要です。

- `Mod` は正の `int` です。除算を使わないので、素数でなくても構いません。`Mod = 1` なら、下の例外を投げる場合を除いて $0$ です。
- 空文字列、他の登録の部分文字列、同じ文字列の重複は条件に影響しないので省かれます。同じ ID の別の登録は別のパターンとして、それぞれ含む必要があります。省いた後に残る、どの別の語にも含まれない相異なる語の数を $k$ とします。非空の登録がなければ $k=0$ です。
- `length < 0` は `std::invalid_argument`、$k\ge 64$ は `std::length_error` です（`length` が小さくても投げます）。内部の巡回バッファが `std::vector` の `max_size()` を超えるときも `std::length_error` です。
- $2^k$ に比例する時間がかかるので、$k$ が小さいときに使います。

境界の扱いは次のとおりです。

- $k=0$: $\mathrm{siz}^{\mathrm{length}}$。`length` が $0$ なら $1$ です。
- $k>\mathrm{length}$、または最長の語が `length` より長い: $0$。
- 非空の語が残り、最長の語の長さがちょうど `length`: $k=1$ なら $1$、そうでなければ $0$。語が残らない（$k=0$）場合は上の規則に従い、`length` が $0$ なら通常の法で $1$ です。
- 残る語がすべて 1 文字: 禁止する文字数 $i$ の部分集合をまとめた $\sum_{i=0}^{k}(-1)^i\binom{k}{i}(\mathrm{siz}-i)^{\mathrm{length}}$。二項係数はパスカルの三角形で求めます。

一般の場合の計算量は、次のようになります。残る語を $w_1,\dots,w_k$（長さ $n_i$）とすると、$D=\max_i n_i$ です。$w_j$ の長さ $\ell$（$1\le\ell<\min(n_i,n_j)$）の接尾辞が $w_i$ の長さ $\ell$ の接頭辞に一致する組 $(i,j,\ell)$（$i=j$ も含む）の総数を $J$ とします。$J\le k^2(D-1)$ です。

- 時間: $O(\mathrm{siz}\,V+2^k\cdot\mathrm{length}\cdot(k+J+1))$。第 1 項は `parent`、`depth` の初回の作表です。
- 領域: $O(V+J+(D+1)(k+1))$。`length` には依存しません。

## 注意点

- `add` は `build` 前、検索・集約は `build` 後です。`assert` で確認しています。
- 添字や状態番号の範囲外は検査しません。`getID` や `get_cnt` は範囲内の値を渡します。
- 状態数、登録数、ID 枠数は `int` の範囲に収めます（上限は「構築」の項）。`count` の総数と `count_each` の ID ごとの件数は `long long` に収まる必要があり、オーバーフローは検査しません。
- 列挙（`find_first`、`find_all`、`for_each_match`）は、本文の長さが `INT_MAX` ちょうどまで扱えます。`INT_MAX` 文字を読んだ後に、さらに次の 1 文字を処理しようとすると `std::length_error` です。
- `const` のメンバ関数でも、初回に内部の表を作るものがあります（`parent`、`depth`、`subtree_range`、`output_link`、`match_ids`、`prepare_matches`、`find_*`、`for_each_match`、`count_containing_all`）。同じ辞書に対して複数スレッドから同時に初回の呼び出しをしないでください。

## アルゴリズム

登録文字列から Trie を作り、BFS で失敗リンク（文字列の最長の真の接尾辞で Trie にある状態）を求めます。無い遷移は失敗リンク先の遷移で補い、完成した遷移表を持ちます。`siz` が $8$ 以上のときは、子が $0$ 個か $1$ 個の状態の行を、失敗リンク先の行のコピーに $1$ 辺を書き足して作ります。結果は同じで、上界は $O(\mathrm{siz}\,V)$ のままです。根以外の $v$ では、`get_cnt(v)` は $v$ 自身の登録数と `get_cnt(failure_link(v))` の和です。根の `get_cnt(0)` は空パターンの登録数です。失敗リンクを辺とした木が失敗木で、状態 $v$ の部分木は $v$ を接尾辞に持つ状態の集合です。

`build_links` は遷移表を作らず、登録順に Trie を作ってから失敗リンクを求めます。ある頂点の失敗リンクを求めるとき、親の失敗リンクが未確定なら、(頂点, 再開位置) を積んで先に親を解決します。依存先は真に浅いので循環しません。

`count_containing_all` は、他の語に含まれる登録を除いた極大な語 $w_1,\dots,w_k$ について、包除原理で数えます。長さを $T$（= `length`）として、語の部分集合 $S$ ごとに「$S$ のどの語も含まない長さ $t$ の列」の個数 $F_S(t)$ を求めます。答えは $\sum_{S}(-1)^{\lvert S\rvert}F_S(T)$ で、$S=\emptyset$ の項は $\mathrm{siz}^T$ です。$G_i(t)$ を「長さ $t$ の列で、末尾が $w_i$ で、それより前に $S$ の語を含まないもの」（初めて違反するのが末尾の $w_i$）とし、$O_{ji}$ を上の重なりの長さ $\ell$ の集合とします。

$$F_S(t)=\mathrm{siz}\,F_S(t-1)-\sum_{i\in S}G_i(t)$$

$$G_i(t)=F_S(t-n_i)-\sum_{j\in S}\sum_{\ell\in O_{ji}}G_j(t-n_i+\ell)$$

初期値は $F_S(0)=1$、$G_i(0)=0$ で、$t<0$ の $F_S(t)$ と $G_i(t)$ は $0$ です。語が互いに含み合わないので、末尾の $w_i$ より前の違反は、他の語との重なりでしか起こりません。ここでの重なりには、同じ語の別の出現も含みます（`aa` が `aaa` の中で重なる場合など）。第 2 式で引くのは、禁止語を含まない接頭部に $w_i$ を連結し、その途中で初めて違反が起きた分です。この引き算で過不足なく尽きます。各 $t$ の値は直近 $D$ 文字前までしか参照しないので、$F_S$ と $G_i$ を並べた 1 行を $D+1$ 行分だけ循環して持ち、部分集合ごとに使い回します。

## Verify

次のテストで検証しています。いずれも提出が AC になることや順位を確認したものではありません。

- Library Checker [Aho Corasick](https://judge.yosupo.jp/problem/aho_corasick)（`aho_corasick.test.cpp`）: 公式テストケースで、`build_links` が返す頂点数、親、失敗リンク、終端を検証しています。
- AtCoder の公開サンプル: ABC419 F（`abc419_f.test.cpp`、`read` と `count_containing_all`）、ABC305 G（`abc305_g.test.cpp`、`transition_matrix` と Matrix）。
- 他の版の公開サンプル: ABC362 G（`abc362_g.test.cpp`、`SparseAhoCorasick`）、ABC268 G（`abc268_g.test.cpp`、`WeightedAhoCorasick`）、ABC091 B（`abc091_b.test.cpp`、`DynamicAhoCorasick`）。

`tests/aho_corasick.cpp` は、ランダムな辞書を全探索と照合する回帰テストです。`build_links`、`count_containing_all`、長い本文の分割走査の境界も調べます。検証サイトの判定ではありません。
