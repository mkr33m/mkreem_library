---
title: SparseTrie
documentation_of: //String/SparseTrie.hpp
---

## 概要

文字種が大きいときのための、文字列（または整数列）の多重集合のトライ木です。[Trie](https://mkr33m.github.io/mkreem_library/String/Trie.hpp.html) と同じ操作を持ち、同じ文字列を複数回登録でき、空文字列も登録できます。`Trie` が各ノードに文字種の数だけ遷移の配列を持つのに対し、この木は実在する遷移だけを持ちます。ノードの大きさが文字種によらないので、バイト列（256 種）、Unicode のコードポイント、$10^9$ のような大きな値の整数列でも、領域は登録した総文字数に比例します。

- `s` を接頭辞に持つ登録文字列は何個か（`count_prefix`）
- 登録文字列のうち、`s` の接頭辞になっているものは何か（`for_each_prefix` / `longest_prefix`）
- 登録文字列との最長共通接頭辞（LCP）の長さの最大値・総和（`max_lcp` / `lcp_sum`）

文字種は `SparseTrie<Alphabet, Base>` で決めます。記号は半開区間 $[\mathrm{Base},\mathrm{Base}+\mathrm{Alphabet})$ に入るものだけを登録できます。**既定の `SparseTrie<>` は `Trie<>` と違い、任意のバイト（0〜255）用です**（`Trie<>` は小文字 `a`〜`z`）。C++17 以降で使えます。

`Trie` との使い分けです。

| 状況 | 使うもの |
| --- | --- |
| 小さな文字種（小文字 26 種など） | [Trie](https://mkr33m.github.io/mkreem_library/String/Trie.hpp.html)。遷移を配列で直接引くので単純です。1 ノードの大きさは文字種に比例します |
| 文字種が大きい（任意のバイト列、コードポイント、大きな値の整数列）。`Trie<256, 0>` は 1 ノードが約 1 KB で重い | この木 |
| 整数を 2 進数の文字列として扱い XOR を最大化したい | [BinaryTrie](https://mkr33m.github.io/mkreem_library/DataStructure/BinaryTrie.hpp.html) |
| 複数パターンの出現を本文から探したい | [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) / [SparseAhoCorasick](https://mkr33m.github.io/mkreem_library/String/SparseAhoCorasick.hpp.html) |

登録済みの文字列全体を辞書順に列挙したい、$k$ 番目を求めたい、という用途にはこの木も向きません。

## 使用例

```cpp
#include <climits>
#include <iostream>
#include <vector>
#include "String/SparseTrie.hpp"

int main() {
    SparseTrie<> trie;                 // 既定は任意のバイト（0..255）。大文字や記号も使える。
    trie.insert("Apple");              // 1
    trie.insert("App", 2);             // 2（"App" を 2 個加えた後の個数）
    trie.insert("Apple");              // 2

    std::cout << trie.size() << ' ' << trie.distinct_size() << '\n';           // 4 2
    std::cout << trie.count("App") << ' ' << trie.count_prefix("Ap") << '\n';  // 2 4
    std::cout << trie.contains("apple") << '\n';                               // 0（大文字小文字は別）

    // 登録済みの接頭辞を短い順に (長さ, 個数) で受け取る
    trie.for_each_prefix("Applesauce", [](int len, int cnt) {
        std::cout << len << ' ' << cnt << '\n';  // 3 2 と 5 2
    });
    std::cout << trie.longest_prefix("Applesauce") << ' ' << trie.longest_prefix("Ap") << '\n';  // 5 -1
    std::cout << trie.max_lcp("Apricot") << ' ' << trie.lcp_sum("Apple") << '\n';  // 2 16（5*2 + 3*2）
    std::cout << trie.erase("App") << ' ' << trie.erase_all("Apple") << '\n';      // 1 2

    // 大きな値の整数列: 記号は 0 以上 INT_MAX 未満
    SparseTrie<INT_MAX> ids;
    ids.insert(std::vector<int>{1000000000, 7, 1000000000});
    std::cout << ids.count_prefix(std::vector<int>{1000000000, 7}) << '\n';  // 1
    std::cout << ids.contains(std::vector<int>{-1}) << '\n';                 // 0（範囲外の記号は「ない」として扱う）
}
```

引数の列 `S` には、`Trie` と同じく、`std::string`、`std::string_view`、文字列リテラル、`std::vector<int>`、組み込み配列など、`operator[]` と `std::size` が使え、範囲 for で走査できる型を渡せます。`char` の配列は最初の `'\0'` の手前までを文字列として扱います（リテラルの終端の `'\0'` は含みません）。`char` は `unsigned char` として扱うので、`SparseTrie<>` は符号付きの `char` でも 0〜255 の値で登録します。

## 操作早見表

$n$ は引数 `s` の長さ、$A$ は `Alphabet`、$L$ は `reserve` に渡す総文字数の見積もりです。各文字の遷移は、子が 1 つならそのまま、複数なら記号のビットで分かれる木をたどり、高々 $O(\min(\text{子の数},\log (A+1)))$ です。$A=1$ や空列も含めて、$n$ 文字の操作は $O(1+n\log (A+1))$ と書きます。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `SparseTrie()` / `SparseTrie(L)` | 空のトライ木を作ります。`L` は事前確保（総文字数の上限の見積もり）です。 | 領域の確保のみ |
| `reserve(L)` | 根を除いたノード数 `L` 個分を確保します。`L` が `INT_MAX` 以上なら `std::length_error` です。 | 再確保なしなら $O(1)$、再確保時は $O(\text{既存ノード数})$ |
| `clear()` | すべて削除します。確保済みの容量は残ります。 | ノード数以下 |
| `size()` | 登録数（多重度を含む）を返します。 | $O(1)$ |
| `distinct_size()` | 異なる文字列の数を返します。 | $O(1)$ |
| `empty()` | `size() == 0` かを返します。 | $O(1)$ |
| `insert(s, copies = 1)` | `s` を `copies` 個加え、加えた後の `s` の個数を返します。 | 償却 $O(1+n\log (A+1))$（内部の `vector` の拡張を含む） |
| `erase(s, copies = 1)` | `s` を最大 `copies` 個削除し、実際に削除した個数を返します。 | $O(1+n\log (A+1))$ |
| `erase_all(s)` | `s` をすべて削除し、削除した個数を返します。 | $O(1+n\log (A+1))$ |
| `count(s)` | `s` の個数を返します。なければ $0$。 | $O(1+n\log (A+1))$ |
| `contains(s)` | `count(s) > 0` かを返します。 | $O(1+n\log (A+1))$ |
| `count_prefix(s)` | `s` を接頭辞に持つ登録文字列の個数（多重度を含む）を返します。 | $O(1+n\log (A+1))$ |
| `for_each_prefix(s, f)` | 登録されている `s` の接頭辞ごとに、短い順に `f(長さ, 個数)` を呼びます。 | $O(1+n\log (A+1))$ + `f` |
| `longest_prefix(s)` | 登録されている `s` の接頭辞のうち最長のものの長さを返します。なければ $-1$。 | $O(1+n\log (A+1))$ |
| `max_lcp(s)` | 登録文字列との LCP の最大値を返します。空なら $0$。 | $O(1+n\log (A+1))$ |
| `lcp_sum(s)` | 登録文字列（多重度を含む）との LCP の総和を `long long` で返します。 | $O(1+n\log (A+1))$ |

## 仕様と注意

```cpp
template<int Alphabet = 256, int Base = 0>
class SparseTrie;
```

- `Alphabet > 0` が必要です（`static_assert`）。記号は $[\mathrm{Base},\mathrm{Base}+\mathrm{Alphabet})$ に入る必要があり、$\mathrm{Base}+\mathrm{Alphabet}$ が `int` を超えてもかまいません（内部では `long long` で比べます）。たとえば `SparseTrie<INT_MAX, INT_MAX>` は $[2^{31}-1,\,2^{32}-2)$ の `unsigned` を扱えます。
- **範囲外の入力**: 範囲外の記号を `insert` に渡すと `assert` に失敗します（`NDEBUG` を定義すると未定義動作）。一方、`count`・`contains`・`erase`・`erase_all`・`count_prefix` などの検索側は、範囲外の記号を「存在しない」として扱い、`0` や `-1` を返します。`for_each_prefix`・`longest_prefix`・`max_lcp`・`lcp_sum` は範囲外の記号の手前までを調べます。たとえば `SparseTrie<3, -1>` に `std::vector<int>{-1}` だけがあるとき、`count(std::vector<int>{2})` は $0$、`max_lcp(std::vector<int>{-1, 2})` は $1$ です。
- **幅の大きい整数型**: 記号が `long long`, `unsigned long long`, `__int128`, `unsigned __int128` のときも、範囲外の値は切り詰めたり折り返したりせず、範囲外として扱います。たとえば `SparseTrie<3, -1>` に `std::vector<int>{-1}` があっても、`unsigned long long` の最大値や $2^{80}-1$ の `__int128` は一致しません（`Base` が負でも、大きな `unsigned` が負の側に折り返りません）。
- **多重度**: `insert` の `copies` は正、`erase` の `copies` は $0$ 以上でなければなりません。`insert` の後の総数が `int` に収まる必要があります（`copies <= INT_MAX - size()`）。`erase` は登録数を超えて削除せず、`erase(s, 0)` や未登録の `s` では $0$ を返します。
- **空文字列**: 登録できます。`count_prefix("")` は常に `size()` と一致し、`for_each_prefix` は空文字列が登録されていれば長さ $0$ の項目を最初に渡します。`longest_prefix` も、空文字列だけが登録済みなら $0$ を返します。
- **LCP**: `max_lcp` と `lcp_sum` は、検索文字列自身を登録済みなら自分自身との LCP（$n$）も数えます。「これまでに入れた文字列との LCP の総和」を逐次求めるなら、`lcp_sum(s)` を呼んでから `insert(s)` します。
- **メモリ**: ノード（根を除く）は、登録中の文字列の総文字数以下です。1 ノードは `int` 4 個、子が 2 つ以上に分かれる箇所の分岐は `int` 3 個で、分岐の数はノードの数以下です。文字種にはよりません。削除で空いたノードと分岐は再利用します。ノード数が `int` の範囲を超える場合は `std::length_error` を送出します。`reserve` や `SparseTrie(L)` に総文字数を渡すと、ノードの再確保を避けられます。確保量は過去の最大のノード数と `reserve` の指定に依存し、`erase` や `clear` では縮みません。`reserve` は容量の確保だけで、登録できる総文字数の上限にはなりません。
- 登録文字列の列挙、辞書順の $k$ 番目、削除済みを含む履歴の復元はできません。

## Verify

- ALDS1_4_C「Dictionary」: 文字列を `insert` し、`contains` で判定します（`tests/verify/ds_features/ALDS1_4_C.test.cpp`）。
- 回帰テスト: `tests/ds_features.cpp`（256 種すべてのバイト、符号付き・大きな `unsigned`・`__int128` の範囲外、`SparseTrie<INT_MAX, -42>` の整数列を `std::map` による全探索と比較、長さ $2\times10^5$ の列、多重度 `INT_MAX` の登録）。
