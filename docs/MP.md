---
title: MP
documentation_of: //String/MP.hpp
---

## 概要

文字列や整数列の各接頭辞について、自分自身より短い接頭辞と接尾辞の最長一致（最長の真の border）を求める失敗表 `MP(s)` と、パターンを固定した検索・集計用のクラス `KMP`、周期・回文・巡回・重ね連結の自由関数を提供します。時間は入力長に対して線形です。結果の列を作る `replace_all` などは、出力の長さも加わります。`#include "String/MP.hpp"` で使え、C++17 以降が必要です。

| やりたいこと | 使うもの |
| --- | --- |
| 失敗表だけが欲しい | `MP(s)`（`fail[0] = -1`）、`prefix_function(s)`（先頭の $-1$ を除く） |
| パターンの検索、個数、分割、置換 | `KMP` の `find_all`、`count`、`split`、`replace_all` など |
| 消すと新しい一致ができる削除 | `KMP::erase_all`。1 文字ずつ処理するなら [RollbackMP](https://mkr33m.github.io/mkreem_library/String/RollbackMP.hpp.html) |
| 接頭辞ごとの border、周期、反復 | `KMP` の `longest_border`、`min_period`、`repeat_count` など |
| 各長さの接頭辞の出現回数と位置 | `KMP` の `prefix_counts`、`prefix_first_positions`、`prefix_last_positions` |
| 本文を 1 文字ずつ流す | `KMP::matcher()`（パターン固定）、[OnlineMP](https://mkr33m.github.io/mkreem_library/String/OnlineMP.hpp.html)（列自身の失敗表を伸ばす） |
| border を木として何度も問い合わせる | [BorderTree](https://mkr33m.github.io/mkreem_library/String/BorderTree.hpp.html) |
| 遷移を DP や行列累乗に載せる | [KMPAutomaton](https://mkr33m.github.io/mkreem_library/String/KMPAutomaton.hpp.html)。複数のパターンは [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) |
| 回文、巡回（回転）、重ね連結 | 自由関数（API の各節） |
| Z 配列との変換 | `mp_to_z`、`z_to_mp` |

### 他の文字列ライブラリとの使い分け

上の表は MP と KMP の中での選び方です。問題の形に応じて、次のライブラリと使い分けます。

| 問題の形 | 使うもの |
| --- | --- |
| 固定したパターン 1 個の検索、border、周期、完全反復、接頭辞の出現回数 | `KMP`（このページ）。本文は 1 回走査し、確率的な判定は使わない |
| 複数のパターンを本文から探す、禁止パターンを避ける DP | [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html)。文字種が大きいときは [SparseAhoCorasick](https://mkr33m.github.io/mkreem_library/String/SparseAhoCorasick.hpp.html) |
| 登録した文字列の集合に対する接頭辞の個数や最長共通接頭辞 | [Trie](https://mkr33m.github.io/mkreem_library/String/Trie.hpp.html) |
| 任意の部分文字列どうしの比較、LCP、辞書順、異なる部分文字列の個数を正確に求める | [SuffixArray](https://mkr33m.github.io/mkreem_library/String/SuffixArray.hpp.html) |
| 部分文字列の一致・回文・LCP の比較を何度も行い、確率的な判定でよい | [RollingHash](https://mkr33m.github.io/mkreem_library/String/RollingHash.hpp.html)（末尾の追加・削除も可）。途中の更新は [DynamicRollingHash](https://mkr33m.github.io/mkreem_library/String/DynamicRollingHash.hpp.html)、[EditableRollingHash](https://mkr33m.github.io/mkreem_library/String/EditableRollingHash.hpp.html) |
| すべての中心の最長回文、任意の区間が回文かの $O(1)$ 判定 | [Manacher](https://mkr33m.github.io/mkreem_library/String/Manacher.hpp.html)。MP は接頭辞・接尾辞の回文だけを扱う（`palindromic_prefixes` など） |

## 使用例

次の例はそれぞれ 1 ファイルで完結する形で書いています。出力の整形用に `print` を毎回定義しています。

### 失敗表と文字列の検索

`MP(s)` は従来どおり、長さ $n+1$ で `fail[0] = -1` の失敗表です。パターンは `KMP` に渡します。一致は開始位置（$0$ 始まり）で返ります。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/MP.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    print(MP("ababa"));                          // 失敗表。fail[0] = -1

    KMP kmp("aba");
    const std::string text = "ababa";
    print(kmp.find_all(text));                   // 一致の開始位置（重なりを含む）
    std::cout << kmp.count(text) << ' ' << kmp.count_non_overlapping(text) << '\n';
    print(kmp.find_non_overlapping(text));       // 左から選んだ、重ならない一致
    std::cout << kmp.find_first("xxabay") << ' ' << kmp.find_first("xyz") << '\n';

    auto m = kmp.matcher();                      // 1 文字ずつ流す。kmp を借りる
    for (char c : text) std::cout << m.push_back(c);
    std::cout << ' ' << m.count() << ' ' << m.matched_length() << '\n';
}
```

結果です。

```text
-1 0 0 1 2 3
0 2
2 1
0
2 -1
00101 2 3
```

### 周期と完全反復

`min_period` は、最後の繰り返しが途中で切れていてもよい周期です。`repeat_count` と `primitive_root` は、ある $w$ を $k$ 回並べた完全な反復だけを見ます。`abcabca` の最小周期は $3$ ですが、$7$ は $3$ で割り切れないので完全反復ではありません。

`min_append_for_repetition` は、末尾に最小で何文字足せば、ある列の $2$ 回以上の繰り返しにできるかを返します。最小周期だけでなく第 $2$ 周期も試します。`aabaabaaabaabaa` は、最小周期 $7$ に合わせると $6$ 文字ですが、周期 $10$ に合わせると $5$ 文字で済みます。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/MP.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    KMP a("abcabc");
    KMP b("abcabca");
    std::cout << a.min_period() << ' ' << a.primitive_root() << ' ' << a.repeat_count() << '\n';
    std::cout << b.min_period() << ' ' << b.primitive_root() << ' ' << b.repeat_count() << '\n';
    print(b.borders());                          // 長さ 1 の "a" と 4 の "abca"
    print(b.periods());                          // 最小周期 3 から全体の長さ 7 まで
    std::cout << b.min_append_for_repetition() << '\n';       // "bc" を足すと (abc) の 3 回
    std::cout << b.longest_border(4) << ' ' << b.min_period(4) << '\n';   // 長さ 4 の接頭辞 "abca"

    KMP c("aabaabaaabaabaa");
    std::cout << c.min_period() << ' ' << c.min_append_for_repetition() << '\n';
}
```

結果です。

```text
3 abc 2
3 abcabca 1
1 4
3 6 7
2
1 3
7 5
```

### 接頭辞ごとの集計

長さ $k$（$0\le k\le m$）の接頭辞が、本文やパターン自身の中に何回、どこに現れるかを、全 $k$ について一度に求めます。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/MP.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    KMP kmp("aab");
    const std::string text = "aaabaab";
    print(kmp.prefix_counts(text));              // 長さ k の接頭辞の出現回数
    print(kmp.prefix_first_positions(text));     // 最初の開始位置
    print(kmp.prefix_last_positions(text));      // 最後の開始位置

    KMP s("ABACABA");
    print(s.prefix_counts());                    // パターン自身の中での出現回数
    for (auto [len, cnt] : s.border_counts()) std::cout << len << ' ' << cnt << '\n';
    std::cout << s.longest_border_at_least(3) << ' ' << s.longest_repeated_prefix(2) << '\n';

    KMP t("abababab");                           // 重ならない border（長さ i で 2k <= i）
    print(t.non_overlapping_border_lengths());
    print(t.non_overlapping_border_counts());
}
```

結果です。

```text
8 5 3 2
0 0 0 1
7 5 4 4
8 4 2 2 1 1 1 1
1 4
3 2
1 3
0 0 0 1 2 1 2 3 4
0 0 0 1 1 1 1 2 2
```

`ABACABA` の border は長さ $1$（`A`、4 回）と長さ $3$（`ABA`、2 回）です。`longest_border_at_least(3)` は $3$ 回以上現れる border のうち最長の $1$、`longest_repeated_prefix(2)` は $2$ 回以上現れる接頭辞のうち最長の $3$ です。

### 分割・置換・連鎖削除

`split`、`replace_all`、`erase_all` は空でないパターンが必要です。`replace_all` は重ならない一致を一度に置き換えるだけですが、`erase_all` は消した後にできる新しい一致も消します。

```cpp
#include <iostream>
#include <string>
#include "String/MP.hpp"

int main() {
    KMP ab("ab");
    for (const std::string& piece : ab.split("xabyabz")) std::cout << '[' << piece << ']';
    std::cout << '\n';
    std::cout << ab.replace_all("xabyabz", "--") << '\n';

    KMP abc("abc");
    std::cout << abc.replace_all("aabcbc", "") << '\n';          // 1 回消すだけ
    std::cout << '[' << abc.erase_all("aabcbc") << "]\n";        // 連鎖して全部消える
}
```

結果です。

```text
[x][y][z]
x--y--z
abc
[]
```

### 整数列と組み込み配列

要素が `==` で比較できれば、座標圧縮や区切り文字なしで整数列を扱えます。`char` 以外の組み込み配列は、配列全体を 1 つの列として読みます。

```cpp
#include <iostream>
#include <vector>
#include "String/MP.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    const int text[] = {2, 0, 2, 0, 2};
    const int key[] = {2, 0, 2};
    print(MP(text));                             // 文字列 "ababa" と同じ形
    KMP kmp(key);                                // KMP<int>
    print(kmp.find_all(text));

    const std::vector<long long> big = {-5000000000LL, 7, -5000000000LL, 7};
    const std::vector<long long> pattern = {-5000000000LL, 7};
    std::cout << KMP(pattern).count(big) << '\n';
}
```

結果です。

```text
-1 0 0 1 2 3
0 2
2
```

### 回文・巡回・重ね連結・Z 配列

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/MP.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    // 回文
    std::cout << shortest_palindrome_append("abc") << ' ' << shortest_palindrome_prepend("abc") << '\n';
    print(palindromic_prefixes("aabcb"));        // 回文である接頭辞の長さ
    print(palindromic_suffixes("aabcb"));

    // 巡回。a を左に i 回転すると b になる i
    std::cout << rotation_offset("abcde", "cdeab") << ' ' << is_rotation("abc", "acb") << '\n';
    print(rotation_offsets("abab", "baba"));
    print(KMP("aba").find_in_cyclic("ab"));      // "ab" を巡回して読むと 0 から "aba"

    // 重ね連結。a の接尾辞と b の接頭辞を重ねる
    std::cout << overlap("abcab", "abcd") << ' ' << merge_overlap("abcab", "abcd") << '\n';
    std::cout << merge_overlaps(std::vector<std::string>{"abc", "bcd", "cde"}) << '\n';

    // MP 表と Z 配列
    print(mp_to_z(MP("ababa")));
    print(z_to_mp(mp_to_z(MP("ababa"))));
}
```

結果です。

```text
abcba cbabc
1 2
1 3
2 0
1 3
0
2 abcabcd
abcde
5 0 3 0 1
-1 0 0 1 2 3
```

## 用語と入力

| 用語 | 意味 |
| --- | --- |
| $m$、$n$ | パターン（失敗表を作る列）の長さ、本文の長さ |
| 長さ $i$ の接頭辞 | 先頭 $i$ 要素。`fail[i]` や `longest_border(i)` の `i` は文字の位置ではなく長さで、$0\le i\le m$ |
| 真の border | 接頭辞かつ接尾辞で、全体より短いもの。`borders` などが返すのは長さ $1$ 以上のものだけ |
| 周期 $p$ | すべての $k$ で $s[k]=s[k+p]$。最後の繰り返しが切れていてもよく、全体の長さ自身も周期 |
| 完全反復 | ある $w$ を $k$ 回並べた $w^k$。周期 $p$ が長さ $i$ を割り切るときだけ成り立つ |

渡せる列は次のとおりです。要素は `==` で比較できればよく、座標圧縮や区切り文字は要りません。

| 渡すもの | 読まれ方 |
| --- | --- |
| `std::string`、`std::string_view`、`const char*`、文字列リテラル | 文字列。リテラルや `char` の配列は最初の `'\0'` まで（なければ配列全体） |
| `std::vector<T>`、`std::array<T, N>` など | `size()`、`operator[]`、`begin()`、`end()` を持つ列 |
| `int a[5]` など `char` 以外の組み込み配列 | 配列全体の $5$ 要素。`'\0'` では切らない |

`'\0'` を含むバイト列は `std::string` か `std::string_view` で渡します。長さは `INT_MAX` 未満で、超えると `std::length_error` です。

`split`、`replace_all`、`erase_all`、`merge_overlap`、`merge_overlaps`、`shortest_palindrome_append`、`shortest_palindrome_prepend` が返す列は、文字列を渡したときは `std::string`、それ以外は `std::vector<要素型>` です。

## API

### 失敗表と Z 配列

| 関数 | 内容 |
| --- | --- |
| `MP(s)` | 長さ $n+1$ の `std::vector<int>`。`fail[0] = -1`、`fail[i]`（$1\le i\le n$）は長さ $i$ の接頭辞の最長の真の border の長さ（なければ $0$） |
| `prefix_function(s)` | `MP(s)` から先頭の $-1$ を除いた長さ $n$ の配列。`pi[i]` は長さ $i+1$ の接頭辞の値 |
| `mp_to_z(fail)` | `MP` の表から Z 配列（長さ $n$、`z[0] = n`）を作る。`fail` が空、`fail[0] != -1`、`fail[i]` が $[0,i)$ の外のいずれかなら `std::invalid_argument` |
| `z_to_mp(z)` | Z 配列から `MP` の表を作る。`z[0]` は読まない。`z[i]` が $[0,n-i]$ の外なら `std::invalid_argument`。Z 配列として整合しているかは確かめない |

### KMP の構築

| 操作 | 内容 |
| --- | --- |
| `KMP<T = char>` | `T` は要素型。パターンは `T = char` なら `std::string`、それ以外は `std::vector<T>`（型名 `KMP<T>::Sequence`）で持つ |
| `KMP()` | 空のパターン |
| `KMP(pattern)` | `pattern` から作る。`KMP kmp(s)` で `T` は `s` から推論される。`std::string` や `std::vector<T>` の右辺値は移動する |
| `build(pattern)` | パターンを置き換える。`prepare_search()` の表や、遅延構築した表は捨てる |
| `reserve(n)` | 長さ $n$ のパターン用の領域を確保。$n<0$ または `INT_MAX` なら `std::length_error` |
| `size()`、`empty()`、`pattern()` | パターンの長さ、空かどうか、パターン（`const Sequence&`） |
| `fail()`、`operator[](i)` | `MP` と同じ失敗表（長さ $m+1$、`fail()[0] = -1`）と、その `i` 番目 |

### border・周期・反復

引数 `i` は接頭辞の長さ $0\le i\le m$ で、既定の $-1$ はパターン全体（$m$）です。

| 関数 | 戻り値 |
| --- | --- |
| `longest_border(i)` | 長さ $i$ の接頭辞の最長の真の border の長さ。なければ $0$ |
| `shortest_border(i)` | 最短の（長さ $1$ 以上の）border の長さ。なければ $0$ |
| `border_count(i)` | 長さ $1$ 以上の真の border の個数 |
| `borders(i)` | その border の長さすべて。昇順 |
| `min_period(i)` | 最小周期 `i - fail[i]`。$i=0$ なら $0$ |
| `periods(i)` | 周期すべて。昇順で、$i$ 自身を含む。$i=0$ なら空 |
| `primitive_root_length(i)` | 接頭辞が $w^k$ と書けるときの最短の $\lvert w\rvert$。書けなければ $i$ |
| `primitive_root(i)` | その $w$ |
| `repeat_count(i)` | 上の $k$。$i=0$ なら $0$ |
| `is_primitive(i)` | `repeat_count(i) == 1`。空は偽 |
| `min_append_for_repetition(i)` | 末尾に（自由に選んだ）文字を足して、ある列の $2$ 回以上の繰り返しにするのに必要な最小の文字数。$i=0$ なら $0$ |

`min_period(i)` が $i$ を割り切らないとき、完全反復は作れず、`primitive_root_length(i) = i`、`repeat_count(i) = 1` になります。`min_append_for_repetition` は、border がない（`min_period(i) == i`）なら $i$、すでに $2$ 回以上の完全反復なら $0$ です。`abcabca` は border があるので、$i$ ではなく $2$ です。

### 接頭辞ごとの集計

戻り値が長さ $m+1$ の `std::vector<int>` のものは、添字 $k$ が接頭辞の長さです。

| 関数 | 内容 |
| --- | --- |
| `prefix_counts()` | パターン自身の中で、長さ $k$ の接頭辞が現れる回数（重なりを含む）。$k=0$ は $m+1$ |
| `prefix_counts(text)` | 本文の中での同じ回数。$k=0$ は $n+1$、$k=m$ は `count(text)` |
| `prefix_first_positions(text)` | 長さ $k$ の接頭辞が本文に最初に現れる開始位置。なければ $-1$。$k=0$ は $0$ |
| `prefix_last_positions(text)` | 最後に現れる開始位置。なければ $-1$。$k=0$ は $n$ |
| `border_counts()` | 全体の長さ $1$ 以上の真の border それぞれについて、`(長さ, パターン内での出現回数)` の組。長さの昇順 |
| `longest_border_at_least(k)` | パターン内に $k$ 回以上現れる、全体の最長の border の長さ。なければ $0$ |
| `longest_repeated_prefix(k)` | パターン内に $k$ 回以上現れる最長の接頭辞の長さ。$k\le1$ なら $m$ |
| `non_overlapping_border_lengths()` | 長さ $m+1$。`res[i]` は、長さ $i$ の接頭辞の border $k$ のうち $2k\le i$（接頭辞と接尾辞が重ならない）を満たす最長のもの。なければ $0$。全接頭辞ぶんを線形時間で求める |
| `non_overlapping_border_counts()` | `res[i]` は、長さ $i$ の接頭辞の border $k$ のうち $2k\le i$ を満たすものの個数 |

`prefix_counts()` は値で返すので、呼ぶたびに $O(m)$ のコピーがかかります。

### 検索

`text` は上の「渡せる列」です。一致は開始位置で返し、終了位置は開始位置に `size()` を足した値です。

| 関数 | 内容 |
| --- | --- |
| `for_each_match(text, f)` | 一致の開始位置を昇順に `f(int)` へ渡す。重なりも含む |
| `find_all(text)` | 同じ開始位置の `std::vector<int>` |
| `find_first(text)`、`find_last(text)` | 最小・最大の開始位置。なければ $-1$。`find_first` は最初の一致で止まる |
| `contains(text)` | 一致があるか |
| `count(text)` | 重なりを含む一致の個数（`int`） |
| `find_non_overlapping(text)` | 左から貪欲に選んだ、重ならない一致の開始位置 |
| `count_non_overlapping(text)` | その個数 |
| `find_in_cyclic(text)` | `text` を巡回させて読んだとき一致する開始位置 $i\in[0,n)$。パターンが `text` より長くてもよい |
| `match_lengths(text)` | 長さ $n+1$。`res[e]` は、`text` の先頭 $e$ 要素の接尾辞と一致するパターンの接頭辞の最大長。`res[e] == size()` なら `text[e-m, e)` が一致 |
| `step(j, x)` | 一致長 $j$（$0\le j\le m$）の状態から `x` を読んだ後の一致長。$j=m$ からも呼べる |
| `prepare_search()` | 照合用の表を作る。任意で、結果は変わらない |

### 逐次入力（Matcher）

`kmp.matcher()` が返す `KMP<T>::Matcher` は、本文を 1 要素ずつ、または列ごとに流して一致を数えます。

| 操作 | 内容 |
| --- | --- |
| `push_back(x)` | 1 要素を読む。直後にパターン全体と一致したら `true` |
| `feed(text)` | 列を順に読み、その間に見つかった一致の個数（`int`）を返す |
| `matched_length()` | 今の一致長 |
| `count()` | これまでの一致の総数（`long long`） |
| `reset()` | 読む前の状態に戻す |

`kmp` が左辺値のときの `kmp.matcher()` は `kmp` を借りるだけなので、`kmp` が生きている間だけ使えます。`KMP(...).matcher()` や `std::move(kmp).matcher()` はパターンごと所有します。

```cpp
KMP kmp("aba");
auto m1 = kmp.matcher();          // kmp を借りる
auto m2 = KMP("aba").matcher();   // パターンごと所有する
kmp.build("abab");                // m1 の状態は古いパターンのもの。作り直すか reset() する
```

### 分割・置換・連鎖削除

3 つとも、パターンが空だと `std::invalid_argument` です。

| 関数 | 内容 |
| --- | --- |
| `split(text)` | 重ならない一致（左から貪欲）で `text` を区切った断片の `std::vector`。一致がなければ `text` 全体の 1 個。端の一致では空の断片ができる |
| `replace_all(text, replacement)` | 重ならない一致をすべて `replacement` に置き換えた列。`replacement` は空でもよい。置き換えた結果を再び走査はしない |
| `erase_all(text)` | `text` を左から 1 要素ずつ末尾に積み、末尾がパターンと一致したら、その一致を消す。消した後にできる一致も続けて消す |

### 重ね連結

`a` の接尾辞と `b` の接頭辞が一致する長さを「重なり」と呼びます。

| 関数 | 内容 |
| --- | --- |
| `overlap(a, b)` | 重なりの最大値（$\min(\lvert a\rvert,\lvert b\rvert)$ 以下）。なければ $0$ |
| `overlaps(a, b)` | 重なりの長さすべて。昇順。長さ $1$ 以上だけで、$0$ は含まない |
| `append_overlap(a, b)` | `a` に、重なりを除いた `b` の残りを足す。`a` は `std::string` や `std::vector` など `insert` を持つ列で、書き換わる |
| `merge_overlap(a, b)` | `a` の複製に同じ操作をした列 |
| `merge_overlaps(words)` | `words`（`std::vector<std::string>` など）を先頭から順に、それまでの結果の末尾との最大の重なりで連結した列 |

### 回文

| 関数 | 内容 |
| --- | --- |
| `longest_palindromic_prefix(s)`、`longest_palindromic_suffix(s)` | 回文である最長の接頭辞・接尾辞の長さ。空なら $0$ |
| `palindromic_prefixes(s)`、`palindromic_suffixes(s)` | 回文である接頭辞・接尾辞の長さすべて。昇順。長さ $1$ 以上だけで、空は含まない |
| `min_prepend_palindrome(s)`、`min_append_palindrome(s)` | 先頭・末尾に足して全体を回文にする最小の文字数 |
| `shortest_palindrome_prepend(s)` | `s` で終わる最短の回文（先頭に足す） |
| `shortest_palindrome_append(s)` | `s` で始まる最短の回文（末尾に足す） |

### 巡回（回転）

`a` を左に $i$ 回転した列は `a[i..n) + a[0..i)` です。

| 関数 | 内容 |
| --- | --- |
| `rotation_offset(a, b)` | `a` を左に回して `b` に一致させる最小の $i$（$0\le i<n$）。なければ $-1$。長さが違えば $-1$ |
| `rotation_offsets(a, b)` | そのような $i$ すべて。昇順。長さが違えば空 |
| `is_rotation(a, b)` | 回転して一致するか |
| `count_distinct_rotations(s)` | 異なる回転の個数 |

## 空入力

| 入力 | 結果 |
| --- | --- |
| 空の列の `MP`、`prefix_function` | `{-1}`、空 |
| 空のパターンの `KMP`（`KMP()`、`KMP("")`） | 全位置 $0,\dots,n$ で一致する。`find_all` と `find_non_overlapping` は $0,\dots,n$、`count` と `count_non_overlapping` は $n+1$、`find_first` は $0$、`find_last` は $n$、`contains` は真。`find_in_cyclic` は $n\ge1$ なら $0,\dots,n-1$、$n=0$ なら `{0}`。`split`、`replace_all`、`erase_all` は `std::invalid_argument`。`min_period`、`repeat_count`、`min_append_for_repetition` は $0$、`is_primitive` は偽、`prefix_counts()` は `{1}`、`step` は常に $0$。`matcher()` は `count()` が最初から $1$ で、`push_back` は毎回 `true` |
| 空の本文（パターンは空でない） | `find_all` は空、`find_first` は $-1$、`count` は $0$。`split` は空の断片 1 個、`replace_all` と `erase_all` は空。`prefix_counts(text)` は先頭だけ $1$、`prefix_first_positions` と `prefix_last_positions` は先頭だけ $0$ で他は $-1$。`match_lengths` は `{0}` |
| 回文・巡回 | 空の列では `longest_palindromic_*` は $0$、`palindromic_*` は空、`shortest_palindrome_*` は空の列。`rotation_offset("", "")` は $0$、`is_rotation` は真、`rotation_offsets` は `{0}`、`count_distinct_rotations` は $1$ |
| 重ね連結 | 空の列があれば `overlap` は $0$、`overlaps` は空。`merge_overlaps` に空の `words` を渡すと空の列 |
| Z 変換 | `mp_to_z({-1})` は空、`z_to_mp({})` は `{-1}` |

## 計算量

| 処理 | 時間 |
| --- | --- |
| `MP`、`prefix_function`、`KMP` の構築と `build`、`mp_to_z`、`z_to_mp` | $O(m)$ |
| `for_each_match`、`find_all`、`find_first`、`find_last`、`find_non_overlapping`、`contains`、`count`、`count_non_overlapping`、`split` | $O(n)$（出力も $O(n)$ 以内）。構築の $O(m)$ は別 |
| `replace_all` | 入力（本文と `replacement`）と出力の長さの和。`replacement` が長いと、出力は本文より長くなる。構築の $O(m)$ は別 |
| `match_lengths`、`prefix_*(text)`、`erase_all`、`find_in_cyclic` | $O(n+m)$ |
| `step`、`Matcher::push_back` | 連続して呼んだとき 1 回あたり償却 $O(1)$。単発の最悪は $O(m)$ |
| `longest_border`、`min_period`、`primitive_root_length`、`repeat_count`、`is_primitive`、`min_append_for_repetition` | $O(1)$ |
| `borders`、`periods`、`primitive_root` | 戻り値の大きさ |
| `shortest_border`、`border_count`、`border_counts`、`longest_border_at_least`、`longest_repeated_prefix` | 初回に遅延構築の表で $O(m)$。以後は表引き。`border_counts` と `longest_border_at_least` は border の個数に、`longest_repeated_prefix` は $O(\log m)$ に比例 |
| `prefix_counts()` | 毎回 $O(m)$。表の構築は初回だけだが、値で返すので呼ぶたびに全体をコピーする |
| `non_overlapping_border_lengths`、`non_overlapping_border_counts` | $O(m)$ |
| 回文、巡回、`count_distinct_rotations` | 入力長に線形 |
| `overlap`、`overlaps` | $O(\lvert b\rvert+1)$。`a` の長さを定数時間で取れるときの値。`a` が `const char*` や `char` の配列なら、最初の `'\0'` を探す $O(\lvert a\rvert)$ が別に加わる |
| `merge_overlaps` | 全単語の長さの和 |

検索の関数は本文を複製せずに読みます。`KMP` が持つのはパターン、失敗表、遅延構築の表で、空間は $O(m)$ です。

## 注意点

- 長さと添字: `fail[i]`、`longest_border(i)` などの `i` は接頭辞の長さです。`KMP` の `i` の既定値 $-1$ は全体を表します。範囲外の `i` は `assert` だけで検査し、`NDEBUG` では未定義動作です。
- 一致の位置: `find_*` と `for_each_match` が返すのは一致の開始位置です。空パターンは全位置 $0,\dots,n$ で一致するので、非空パターンの $0,\dots,n-m$ とは範囲が違います。
- border と並び: 列挙はすべて昇順です。border は空と全体を含まない真のものだけで、`periods` だけは全体の長さを含みます。
- 左回転: `rotation_offset(a, b)` の $i$ は、`a` を左に $i$ 回転した列が `b` になる量です。右回転ではありません。
- 遅延構築: `shortest_border`、`border_count`、`non_overlapping_border_counts`、`prefix_counts()`、`border_counts`、`longest_border_at_least`、`longest_repeated_prefix`、`prepare_search` は、`const` のメンバ関数ですが、初回に内部の表を作ります。複数スレッドから同時に初回を呼ばないでください。`build` は表を捨てます。
- `prepare_search()`: 不一致が分かっている文字との比較を繰り返す遷移を省いた表を、`fail()` とは別に作ります。呼ばなくても結果は同じです。呼んだ後は、検索、`step` を使う関数、`erase_all`、`Matcher` がこの表を使います。`build` の後は呼び直します。
- `matcher()`: 左辺値の `kmp.matcher()` は `kmp` を借りるので、`kmp` より長く生かしてはいけません。`std::move(kmp).matcher()` の後の `kmp` は使いません。`kmp.build(...)` の後は、借りていた `Matcher` の `matched_length()` と `count()` が古いパターンのものになるので、作り直すか `reset()` を呼びます。
- 8 バイト比較: `KMP<char>` で、本文を `std::string`、`std::string_view`、`const char*`、文字列リテラルなど文字列として渡し、パターン長が $8$ 以上のとき、一致の途中でない位置では、先頭 $8$ バイトが等しい位置まで `memcmp` でまとめて読み飛ばします。対象は `for_each_match`、`find_all`、`find_first`、`find_last`、`find_non_overlapping`、`contains`、`count`、`count_non_overlapping`、`split`、`replace_all` です。結果と最悪計算量は変わりません。`std::vector<char>` などの本文や、`step` を使う関数（`find_in_cyclic` や `match_lengths` を含む）、`erase_all`、`Matcher` には使いません。
- `erase_all` と `replace_all`: `replace_all(text, "")` は一致を一度に消すだけで、消した後にできる一致は残します。連鎖して消したいときは `erase_all` です。`erase_all` は、一致の終わりが早いものから消します。パターンがそれ自身と重なるときはこの順序で結果が決まり、`KMP("aba").erase_all("ababa")` は `ba` です。
- `merge_overlaps` は、与えた順に最大の重なりで連結するだけです。語の並びを選ぶ最短共通超過文字列の解法ではありません。
- `mp_to_z` と `z_to_mp` は、入力の値の範囲しか検査しません。失敗表や Z 配列として整合していない入力からは、意味のない結果が返ります。

## アルゴリズム

失敗表は、$\mathrm{fail}[i+1]$ を $\mathrm{fail}[i]$、$\mathrm{fail}[\mathrm{fail}[i]]$、…と短い border をたどりながら、次の文字が続くものを探して求めます。たどる回数は全体で $O(n)$ です。`fail` を親とする木（失敗木）では、長さ $i$ の接頭辞の border は $i$ の祖先です。

集計では、本文の各位置で一致している最長の接頭辞だけを数え、長い順に失敗木の親へ足し込みます。これで各長さの接頭辞の出現回数が得られます。最初・最後の位置は足し込みを最小・最大にします。

`non_overlapping_border_lengths` は、長さ $i$ の答え $k$ から末尾を除くと長さ $i-1$ でも $k-1$ が条件を満たす、という性質を使います。長さ $i-1$ の答えから始め、通常の MP と同様に、$i$ 文字目が続く border まで失敗リンクで縮めてから 1 文字延ばします（続くものがなければ $0$）。その値を $k$ として、$2k>i$ の間はさらに失敗リンクで縮め、半分以下に制限します。

`min_append_for_repetition` は、空（$i=0$）なら $0$、最小周期 $d$ が $i$ に等しい（border がない）なら $i$ を先に返します。それ以外は $0<d<i$ で、$d$ の倍数の長さまで延ばす $(d-i\bmod d)\bmod d$ 文字が基本です。$i-d$ 以下の周期は $d$ の倍数であり、それ以外の周期 $q$ は $q>i-d$ なので、$2$ 回の繰り返しに $2q-i$ 文字以上かかります。これが基本の文字数より短くなり得るのは $2d<i<3d$ のときだけで、そのとき第 $2$ 周期 $q=i-\mathrm{fail}[\mathrm{fail}[i]]$ を試します。

## Verify

- [`tests/verify/mp/ALDS1_14_B.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/ALDS1_14_B.test.cpp.html): [AOJ ALDS1_14_B](https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_B)。`KMP` に `prepare_search()` を呼び、`for_each_match` で一致の開始位置を 1 行ずつ出力します。
- [`tests/verify/mp/abc398_f.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/abc398_f.test.cpp.html): [AtCoder ABC398 F](https://atcoder.jp/contests/abc398/tasks/abc398_f)。`shortest_palindrome_append` で $S$ から始まる最短の回文を出力します。
- [`tests/verify/mp/zalgorithm.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/zalgorithm.test.cpp.html): [Library Checker Z Algorithm](https://judge.yosupo.jp/problem/zalgorithm)。`OnlineMP` の `fail()` を `mp_to_z` に渡します。

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。回帰テスト `tests/mp_core.cpp` は、border、周期、検索、集計、回文、巡回、重ね連結を愚直な定義と比較します。入力は、二値文字列の全列挙、乱択、`'\0'` や負数や極値を含む整数列、8 バイト比較の境界を含みます。
