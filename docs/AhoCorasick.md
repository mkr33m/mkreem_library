---
title: AhoCorasick
documentation_of: //String/AhoCorasick.hpp
---

## 概要

複数のパターンを登録し、本文中の出現を一度の走査で数えたり列挙したりします。`add` と `build` の後に次のように使い分けます。

- 有無・個数: `contains`、`count`、`count_each`、`count_distinct`
- 位置: `find_first`、`find_all`、`for_each_match`
- 状態を自分で進める DP: `step`、`move`、`to` と `get_cnt`、`forbidden_states`
- 禁止パターンを避ける数え上げ: `transition_matrix`（[Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) に渡せます）
- 失敗木の部分木を使う処理: `failure_tree`、`subtree_range`

文字種が大きいときは [SparseAhoCorasick](https://mkr33m.github.io/mkreem_library/String/SparseAhoCorasick.hpp.html)、パターンの追加・削除は [DynamicAhoCorasick](https://mkr33m.github.io/mkreem_library/String/DynamicAhoCorasick.hpp.html)、登録ごとの重みは [WeightedAhoCorasick](https://mkr33m.github.io/mkreem_library/String/WeightedAhoCorasick.hpp.html) を使います。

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

## 記号

| 記号 | 意味 |
| --- | --- |
| $V$ | 状態数 `size()`。根を含む |
| $L$ | 登録文字列の長さの合計 |
| $A$ | 登録回数（`add` の呼び出し回数） |
| $M$ | ID の枠数 `id_count()`。$A$ とは別 |
| $N$ | 本文の長さ |
| $K$ | `store_matches=true` で保持する一致リストの全要素数 |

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
        std::vector<Seq>{{1000000000000LL, 5}, {5}}, alpha);
    Seq text{5, 1000000000000LL, 5, 7};
    std::cout << alpha.size() << ' ' << ac.count(text) << '\n';
}
```

結果は `2 3` です（`7` は表にないので根に戻る）。`alpha.size()` は重複を除いた個数、`alpha(x)` は番号か $-1$ を返します。

元の要素数を $B$、異なる値の個数を $D$ とすると、前処理は $O(B\log(B+2))$ です。文字の変換は 1 回ごとに $O(\log(D+2))$ かかるので、登録や走査の文字数にこの係数が掛かります。

## 構築

| 操作 | 内容 |
| --- | --- |
| `AhoCorasick(M = 0, mapper = Mapper())` | $M$ 個の ID 枠と根を作る。$M<0$ は `std::invalid_argument` |
| `AhoCorasick(patterns, mapper = Mapper())` | `std::vector<S>` の各要素を ID $0,1,\dots$ で登録し `build` まで行う |
| `add(s, id)` | ID `id` で `s` を登録する。$0\le id<$ `INT_MAX`。$M$ 以上なら枠を広げる |
| `add(s)` | 最小の未使用 ID で登録し、その ID を返す |
| `read()` | 標準入力から空白区切りで $M$ 個を読み、ID $0,1,\dots$ で登録して `build` まで行う |
| `build()` | 失敗リンクと遷移を完成させる。一度だけ |
| `reserve_nodes(n)` | 状態数 $n$ 分の領域を確保 |

登録は `build` の前、検索は後に行います。`build` 前の `to` は Trie の辺（なければ $-1$）、`get_cnt` は直接登録された件数を返します。`add` の ID の扱いは次のとおりです。

- 自動採番は、明示 ID を含めて使われていない最小の ID です。
- 同じ ID を複数回登録すると、`getID` は最後の登録の終端を返します。`count_each` などの集計は全登録分を合算します。ID の重複は想定した使い方でなければ避けます。
- 同じ文字列を異なる ID で登録でき、それぞれ別の一致として数えます。
- 空文字列は根を終端にします。全状態の `get_cnt` に $1$ が加わり、長さ $N$ の本文では $N+1$ 箇所で一致します。
- 状態数 $V$、ID の枠数 $M$、登録数 $A$ はいずれも `INT_MAX` 以下です。超える登録や、`INT_MAX` 以上の明示 ID は `std::length_error` です。

計算量: コンストラクタ $O(M+\mathrm{siz})$。`add` 全体は $O(L+\mathrm{siz}\,V+A+M)$。`build` は $O(\mathrm{siz}\,V)$ で、`store_matches=true` なら一致リストの複製に $O(K)$ が加わります。保持する領域は $O(M+A+\mathrm{siz}\,V+K)$ です。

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

`prepare_matches` の初回費用 $O(V+A)$ は同じ辞書について一度だけです。以後は列挙する件数に比例します。`const` のメンバ関数ですが、初回に内部の表を作るので、複数スレッドから同時に呼ばないでください。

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

## 注意点

- `add` は `build` 前、検索・集約は `build` 後です。`assert` で確認しています。
- 添字や状態番号の範囲外は検査しません。`getID` や `get_cnt` は範囲内の値を渡します。
- 状態番号・件数・ID は `int` に収めます（上限は「構築」の項）。
- 列挙（`find_first`、`find_all`、`for_each_match`）は、本文の長さが `INT_MAX` ちょうどまで扱えます。`INT_MAX` 文字を読んだ後に、さらに次の 1 文字を処理しようとすると `std::length_error` です。

## アルゴリズム

登録文字列から Trie を作り、BFS で失敗リンク（文字列の最長の真の接尾辞で Trie にある状態）を求めます。無い遷移は失敗リンク先の遷移で補い、完成した遷移表を持ちます。根以外の $v$ では、$\mathrm{get\_cnt}(v)$ は $v$ 自身の登録数と $\mathrm{get\_cnt}(\mathrm{fail}(v))$ の和です。根の $\mathrm{get\_cnt}(0)$ は空パターンの登録数です。失敗リンクを辺とした木が失敗木で、状態 $v$ の部分木は $v$ を接尾辞に持つ状態の集合です。

## Verify

ABC305 G（行列と併用）、ABC362 G・ABC268 G・ABC091 B（他の三つの版）の公開サンプルで検証しています。提出が AC になることを確認したものではありません。
