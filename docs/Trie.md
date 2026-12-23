---
title: Trie
documentation_of: //String/Trie.hpp
---

## 概要

文字列（または整数列）の多重集合を管理するトライ木です。同じ文字列を複数回登録でき、空文字列も登録できます。接頭辞に関する次のような問いに、検索文字列の長さ $|s|$ に比例する時間で答えます。

- `s` を接頭辞に持つ登録文字列は何個か（`count_prefix`）
- 登録文字列のうち、`s` の接頭辞になっているものは何か（`for_each_prefix` / `longest_prefix`）
- 登録文字列との最長共通接頭辞（LCP）の長さの最大値・総和（`max_lcp` / `lcp_sum`）

文字種は `Trie<Alphabet, Base>` で決めます。記号は半開区間 $[\mathrm{Base},\mathrm{Base}+\mathrm{Alphabet})$ に入るものだけを登録できます。既定の `Trie<>` は小文字 `a`〜`z` 用です。C++17 以降で使えます。

選び方の目安です。

- 登録済みの文字列全体を辞書順に列挙したい、$k$ 番目を求めたい: この木にはありません。
- 複数パターンの出現を本文から探したい: [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html)
- 整数を 2 進数の文字列として扱い XOR を最大化したい: [BinaryTrie](https://mkr33m.github.io/mkreem_library/DataStructure/BinaryTrie.hpp.html)

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "String/Trie.hpp"

int main() {
    Trie<> trie;                       // 'a'..'z'
    trie.insert("apple");              // 1
    trie.insert("app", 2);             // 2（"app" を 2 個加えた後の個数）
    trie.insert("apple");              // 2

    int n = trie.size();               // 4（多重度を含む）
    int d = trie.distinct_size();      // 2
    int c = trie.count("app");         // 2
    int p = trie.count_prefix("ap");   // 4
    int q = trie.count_prefix("appl"); // 2
    int z = trie.count_prefix("");     // 4（size() と同じ）

    // 登録済みの接頭辞を短い順に (長さ, 個数) で受け取る
    trie.for_each_prefix("applesauce", [](int len, int cnt) {
        std::cout << len << ' ' << cnt << '\n';   // "3 2", "5 2"
    });
    int lp = trie.longest_prefix("applesauce");   // 5
    int none = trie.longest_prefix("ap");         // -1（登録済みの接頭辞がない）

    int mx = trie.max_lcp("apricot");             // 2（"ap" まで一致）
    long long sum = trie.lcp_sum("apple");        // 16（5*2 + 3*2）

    int e = trie.erase("app");                    // 1（1 個だけ削除）
    int all = trie.erase_all("apple");            // 2
    bool has = trie.contains("app");              // true（1 個残っている）

    // 整数列: 記号が -1, 0, 1 の 3 種類
    Trie<3, -1> ints;
    std::vector<int> v = {1, -1, 0};
    ints.insert(v);
    int ic = ints.count_prefix(std::vector<int>{1, -1});  // 1

    (void)n; (void)d; (void)c; (void)p; (void)q; (void)z; (void)lp; (void)none;
    (void)mx; (void)sum; (void)e; (void)all; (void)has; (void)ic;
}
```

引数の列 `S` には、`std::string`、`std::string_view`、文字列リテラル、`std::vector<int>`、組み込み配列など、`operator[]` と `std::size` が使え、範囲 for で走査できる型を渡せます。`char` の配列は最初の `'\0'` の手前までを文字列として扱います（リテラルの終端の `'\0'` は含みません）。`char` は `unsigned char` として扱うので、`Trie<256, 0>` で任意のバイト列を登録できます。

## 操作早見表

$|s|$ は引数の長さ、$L$ は `reserve` に渡す総文字数の見積もりです。

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `Trie()` / `Trie(L)` | 空のトライ木を作ります。`L` は事前確保（総文字数の上限の見積もり）です。 | 領域の確保のみ |
| `reserve(L)` | 根を除いたノード数 `L` 個分を確保します。`L` が `INT_MAX` 以上なら `std::length_error` です。 | 領域の確保のみ |
| `clear()` | すべて削除します。確保済みの容量は残ります。 | ノード数以下 |
| `size()` | 登録数（多重度を含む）を返します。 | $O(1)$ |
| `distinct_size()` | 異なる文字列の数を返します。 | $O(1)$ |
| `empty()` | `size() == 0` かを返します。 | $O(1)$ |
| `insert(s, copies = 1)` | `s` を `copies` 個加え、加えた後の `s` の個数を返します。 | `Alphabet` を定数として $O(\lvert s\rvert)$ 償却（詳細は「仕様と注意」） |
| `erase(s, copies = 1)` | `s` を最大 `copies` 個削除し、実際に削除した個数を返します。 | $O(\lvert s\rvert)$ |
| `erase_all(s)` | `s` をすべて削除し、削除した個数を返します。 | $O(\lvert s\rvert)$ |
| `count(s)` | `s` の個数を返します。なければ $0$。 | $O(\lvert s\rvert)$ |
| `contains(s)` | `count(s) > 0` かを返します。 | $O(\lvert s\rvert)$ |
| `count_prefix(s)` | `s` を接頭辞に持つ登録文字列の個数（多重度を含む）を返します。 | $O(\lvert s\rvert)$ |
| `for_each_prefix(s, f)` | 登録されている `s` の接頭辞ごとに、短い順に `f(長さ, 個数)` を呼びます。 | $O(\lvert s\rvert)$ + `f` |
| `longest_prefix(s)` | 登録されている `s` の接頭辞のうち最長のものの長さを返します。なければ $-1$。 | $O(\lvert s\rvert)$ |
| `max_lcp(s)` | 登録文字列との LCP の最大値を返します。空なら $0$。 | $O(\lvert s\rvert)$ |
| `lcp_sum(s)` | 登録文字列（多重度を含む）との LCP の総和を `long long` で返します。 | $O(\lvert s\rvert)$ |

## 仕様と注意

```cpp
template<int Alphabet = 26, int Base = 'a'>
class Trie;
```

- `Alphabet > 0` が必要です（`static_assert`）。
- **文字範囲**: 登録する記号はすべて $[\mathrm{Base},\mathrm{Base}+\mathrm{Alphabet})$ に入る必要があります。範囲外の記号を `insert` に渡すと `assert` に失敗します。`assert` を無効にしてコンパイルした場合は未定義動作です。一方、`count`・`erase`・`count_prefix` などの検索側は範囲外の記号を「存在しない」として扱い、`0` や `-1` を返します。たとえば `Trie<>` に `"ab"` だけがあるとき、`longest_prefix("abC")` は $2$、`contains("aC")` は偽、`lcp_sum("aC")` は $1$ です。
- **多重度**: `insert` の `copies` は正、`erase` の `copies` は $0$ 以上でなければなりません。`insert` の後の総数が `int` に収まる必要があります（`copies <= INT_MAX - size()`）。`erase` は登録数を超えて削除せず、`erase(s, 0)` や未登録の `s` では $0$ を返します。
- **空文字列**: 登録できます。`count_prefix("")` は常に `size()` と一致し、`for_each_prefix` は空文字列が登録されていれば長さ $0$ の項目を最初に渡します。`longest_prefix` も、空文字列だけが登録済みなら $0$ を返します。
- **LCP**: `max_lcp` と `lcp_sum` は、検索文字列自身を登録済みなら自分自身との LCP（$|s|$）も数えます。「これまでに入れた文字列との LCP の総和」を逐次求めるなら、`lcp_sum(s)` を呼んでから `insert(s)` します。`lcp_sum` は経路上のノードを通る登録数の総和 $\sum_{i=1}^{|s|}\mathrm{pass}_i$ として計算します。
- **メモリ**: 各ノードは `Alphabet + 2` 個の `int` を持ちます。ノード数（根を除く）は、登録中の文字列の総文字数の最大値で抑えられます。`Trie<256, 0>` は 1 ノードあたり約 1 KB です。削除で空いたノードは次の `insert` で再利用します。ノード数が `int` の範囲を超える場合は `std::length_error` を送出します。
- **計算量**: 検索側の操作は $O(|s|)$ で、`Alphabet` の大きさは時間に影響しません。`insert` は、`Alphabet` を固定した定数とみなせば、内部配列の拡張を償却して $O(|s|)$ です。`Alphabet` を可変として数えると、新しく作るノードも、削除で空いたノードの再利用も、初期化ごとに $O(\mathrm{Alphabet})$ かかります。`reserve` などによる再確保では既存ノードを移すので、$O(\text{既存ノード数}\times\mathrm{Alphabet})$ です。`reserve` や `Trie(L)` に総文字数を渡すと再確保を避けられます。
- 登録文字列の列挙、辞書順の $k$ 番目、削除済みを含む履歴の復元はできません。

## Verify

- ABC353 E「Yet Another Sigma Problem」: 文字列を $1$ つずつ `lcp_sum` で問い合わせてから `insert` します（`tests/verify/strings_basis/abc353_e.test.cpp`）。
- 回帰テスト: `tests/strings_basis.cpp`（`std::map` による全探索との比較、空文字列、`Trie<256, 0>` のバイト列、`Trie<3, -1>` の整数列）。
