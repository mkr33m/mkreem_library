---
title: GeneralizedSuffixArray
documentation_of: //String/GeneralizedSuffixArray.hpp
---

複数の文字列（以下、列）の接尾辞をまとめて辞書順に並べる接尾辞配列です。異なる列の接尾辞どうしの LCP（最長共通接頭辞）、部分文字列の大小比較と一致判定を、1 回 $O(1)$ で求められます（順位の差が 2 以上の接尾辞どうしの LCP が初めて必要になったとき、内部の表 (RMQ) を 1 度だけ作ります）。全ての列に共通する最長の部分文字列も求められます。接尾辞は列の末尾で終わり、比較が列の境界を越えることはありません。

列の数を $m$、列 $a$ の文字列を $S_a$（$a=0,\ldots,m-1$）、総文字数を $n=\sum_a\lvert S_a\rvert$ とします。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 1 本の文字列の接尾辞配列・LCP 配列、パターン検索、部分文字列の数え上げ | [SuffixArray](https://mkr33m.github.io/mkreem_library/String/SuffixArray.hpp.html) |
| 複数の列にまたがる接尾辞の順序、LCP、部分文字列の比較 | `GeneralizedSuffixArray` の `[]`、`rank`、`lcp`、`compare`、`equal` |
| 2 本の文字列の最長共通部分文字列 | フリー関数 `longest_common_substring(s, t)`（クラスを作る必要はありません） |
| 3 本以上の文字列の最長共通部分文字列 | メソッド `longest_common_substring()`（2 本でも使えます） |

## 使用例

`String/GeneralizedSuffixArray.hpp` だけを include すれば使えます（`String/SuffixArray.hpp` も読み込まれます）。C++17 以降が必要です。3 本の列で、接尾辞の順序、列をまたぐ LCP と比較、最長共通部分文字列を調べます。

```cpp
#include <iostream>
#include <string>
#include <vector>

#include "String/GeneralizedSuffixArray.hpp"

int main() {
    std::cout << std::boolalpha;
    const std::vector<std::string> strings = {"banana", "ananas", "bandana"};
    const GeneralizedSuffixArray gsa(strings);

    // 列数、空でない接尾辞の総数、列 2 の長さ
    std::cout << gsa.string_count() << ' ' << gsa.size() << ' ' << gsa.length(2) << '\n';  // 3 19 7

    // 辞書順の先頭 2 件。どちらも "a" で、内容が同じなので列番号の小さい順
    for (int k = 0; k < 2; ++k) {
        const auto [a, i] = gsa[k];  // 列 a の位置 i から始まる接尾辞
        std::cout << a << ' ' << i << ' ' << gsa.rank(a, i) << '\n';
    }
    // 0 5 0
    // 2 6 1

    std::cout << gsa.lcp(0, 3, 2, 1) << '\n';            // 2: "ana" と "andana" の共通接頭辞は "an"
    std::cout << gsa.compare(0, 1, 3, 1, 0, 4) << '\n';  // -1: "an" < "anan"
    std::cout << gsa.equal(0, 1, 4, 2, 4, 7) << '\n';    // true: "ana" == "ana"

    // 全ての列に共通する最長の部分文字列
    const auto [starts, len] = gsa.longest_common_substring();
    std::cout << len << '\n';  // 3
    for (int a = 0; a < gsa.string_count(); ++a)
        std::cout << strings[a].substr(starts[a], len) << '\n';  // ana を 3 行

    // 2 本だけならフリー関数。{s での開始位置, t での開始位置, 長さ}
    const auto [x, y, m] = longest_common_substring("banana", "ananas");
    std::cout << x << ' ' << y << ' ' << m << '\n';  // 1 0 5: "anana"
}
```

最長共通部分文字列の開始位置は出現の 1 つ（後述）なので、上の例は開始位置から切り出した文字列を出力しています。

## API 早見表

添字は $0$ 始まり、区間は半開区間です。`gsa` は構築したオブジェクトです。

| 関数 | 説明 | 時間 |
| --- | --- | --- |
| `GeneralizedSuffixArray gsa(strings)` | `const std::vector<std::string>&` から構築します。空の `strings` や空文字列を含む入力も使えます | $O(n+m)$ |
| `gsa.string_count()` | 列数 $m$ | $O(1)$ |
| `gsa.size()` | 空でない接尾辞の総数 $n$ | $O(1)$ |
| `gsa.length(a)` | $\lvert S_a\rvert$ | $O(1)$ |
| `gsa[k]` | 辞書順で $k$ 番目の空でない接尾辞を、`std::pair<int, int>` の `{a, i}`（$S_a[i,\lvert S_a\rvert)$）で返します | $O(1)$ |
| `gsa.rank(a, i)` | 接尾辞 `{a, i}` の順位。`gsa[gsa.rank(a, i)]` が `{a, i}` に戻ります | $O(1)$ |
| `gsa.adjacent_lcp(k)` | `gsa[k]` と `gsa[k + 1]` の LCP | $O(1)$ |
| `gsa.lcp(a, i, b, j)` | $S_a[i,\lvert S_a\rvert)$ と $S_b[j,\lvert S_b\rvert)$ の LCP。同じ接尾辞どうしならその長さ | $O(1)$（順位の差が 2 以上の LCP が初めて必要なとき、RMQ を 1 度だけ構築） |
| `gsa.compare(a, l, r, b, s, t)` | $S_a[l,r)$ と $S_b[s,t)$ の辞書順の比較。`-1`、`0`、`1` のいずれか | 同上 |
| `gsa.equal(a, l, r, b, s, t)` | $S_a[l,r)$ と $S_b[s,t)$ が等しいか | 同上 |
| `gsa.longest_common_substring()` | 全ての列に共通する最長の部分文字列。`std::pair<std::vector<int>, int>` の `{各列での開始位置, 長さ}` | $O(n+m)$ |
| `longest_common_substring(s, t)` | 2 本の文字列の最長共通部分文字列。`std::tuple<int, int, int>` の `{s での開始位置, t での開始位置, 長さ}`。引数は `std::string_view` | $O(\lvert s\rvert+\lvert t\rvert)$ |

引数の範囲は次のとおりです。範囲外は `assert` で検出し、`NDEBUG` を定義すると検査されず動作は未定義です。

- 列番号 `a`、`b` は $[0,m)$ です。順位 `k` は、`gsa[k]` なら $[0,n)$、`adjacent_lcp(k)` なら $[0,n-1)$ です。
- `rank` の `i` は $[0,\lvert S_a\rvert)$ です。`lcp` の `i`、`j` は $[0,\lvert S_a\rvert]$、$[0,\lvert S_b\rvert]$ で、末尾の位置は空の接尾辞を表し、LCP は $0$ です。
- `compare`、`equal` の区間は $0\le l\le r\le\lvert S_a\rvert$、$0\le s\le t\le\lvert S_b\rvert$ です。`compare` は一方が他方の接頭辞なら短い方を小さいとします。`equal` は長さが違えば偽です。

## 列をまたがない比較

各列は独立した文字列です。`lcp` は接尾辞が列の末尾に達したところで数えを止め、`compare` と `equal` は指定した区間の中だけを比べます。次の列の文字が続くことはありません。

内部では、各列の後ろに「全ての文字より小さく、列ごとに異なる」番兵を付けて 1 本の整数列に連結し、その接尾辞配列を作っています。そのため接尾辞の順序は次のとおりです。

- ある接尾辞が別の接尾辞の接頭辞なら、短い方が先に並びます。
- 内容が同じ接尾辞は、列番号の小さい列が先に並びます。`gsa[k]` と `rank` はこの順序です。
- バイトは `unsigned char` の値（$0$ から $255$）で比べます。`char` が符号付きの環境でも順序は変わりません。

## 最長共通部分文字列

全ての列に含まれる部分文字列のうち、最長のものを求めます。メソッドとフリー関数に共通する仕様は次のとおりです。

- 最長の候補が複数あるときは、辞書順で最小の文字列を選びます。
- 開始位置は、その文字列が各列で現れる位置の 1 つです。最も左とは限りません。
- 共通する文字がなければ、長さは $0$、開始位置は全て $0$ です。

メソッドは、列が 0 本なら空の開始位置と長さ $0$、1 本ならその列全体（開始位置 $0$、長さ $\lvert S_0\rvert$）を返します。空の列が 1 本でもあれば長さ $0$ です。フリー関数は、`s` か `t` が空なら、長さの検査より先に `{0, 0, 0}` を返します。

メソッドは、辞書順に並べた空でない接尾辞の上で尺取り法を行います。順位 $l$ から $r$ の接尾辞が全ての列を含むとき、それらの共通接頭辞の長さは、隣接 LCP の $l$ 番目から $r-1$ 番目までの最小値です。窓の中の最小値は単調キューで保つので、RMQ の構築は要りません。窓は順位の小さい方から走査し、より長いときだけ更新するので、同じ長さなら辞書順で最小の文字列が残ります。

フリー関数は、2 本を番兵 1 つで連結した整数列の接尾辞配列と LCP 配列を作り、異なる文字列に由来する隣り合う接尾辞の LCP の最大値を探します。同じ長さなら順位の小さい方を選ぶので、こちらも辞書順で最小の文字列です。

## 制約・計算量・注意点

$N=n+m$ とします。

- 入力は `std::vector<std::string>` だけです。各バイトを $0$ から $255$ の値として扱い、`'\0'` も含められます。構築後は元の文字列を参照しないので、入力は捨てて構いません。
- $N$ は `INT_MAX - 1` 以下、列数 $m$ は `INT_MAX - 256` 以下にしてください。超えると構築時に `std::length_error` を投げます。フリー関数は、`s` と `t` がどちらも空でないときに限り、$\lvert s\rvert+\lvert t\rvert$ が `INT_MAX - 2` 以下の必要があります。超えると `std::length_error` を投げます。どちらかが空なら、この検査より先に `{0, 0, 0}` を返します。
- 構築は線形時間の SA-IS で、$O(N)$ 時間です（内部で [SuffixArray](https://mkr33m.github.io/mkreem_library/String/SuffixArray.hpp.html) を使っています）。構築後は、連結した整数列、接尾辞配列、逆順位、LCP 配列、各位置の列番号を、それぞれ $N$ 個ほどの `int` で保持します。
- `lcp`、`compare`、`equal` が使う区間最小値クエリ (RMQ) は、順位の差が 2 以上の接尾辞どうしの LCP（`compare`、`equal` では区間の開始位置の接尾辞どうし）が初めて必要になった呼び出しで、1 度だけ構築します。同じ接尾辞、順位が隣り合う接尾辞、空の接尾辞や空の区間は RMQ を使わずに答えるので、最初の呼び出しで作るとは限りません。連結した整数列の隣接 LCP 配列（長さ $L=\max(0,N-1)$）を 32 要素ずつのブロックに分け、ブロック内は 32 bit のマスク、ブロック間は Sparse Table で引きます。32 要素そろったブロックの数を $B=\lfloor L/32\rfloor$ とすると、構築は $O(N+B\log(B+1))$ 時間で、Sparse Table は 32 bit `int` なら最大 $26B$ 要素です。構築後の問い合わせは 1 回 $O(1)$ です。事前に構築する関数はないので、構築する呼び出しだけ遅くなります。
- `gsa[k]`、`rank`、`adjacent_lcp`、`longest_common_substring()` は RMQ を使いません。
- `const` のメンバ関数でも、RMQ の構築でオブジェクトの内部を書き換えます。同じオブジェクトを複数のスレッドから同時に呼ばないでください。

## テスト

- `tests/generalized_suffix_array.cpp`: 接尾辞の順序、`rank`、`adjacent_lcp`、`lcp`、`compare`、`equal`、最長共通部分文字列（メソッドと、2 本のときのフリー関数）を愚直解と比べます。空の列、内容が同じ列、`'\0'` や上位バイトを含む列、300 本の列も扱います。
- `tests/verify/suffix_array/longest_common_substring.test.cpp`: Library Checker の Longest Common Substring の入出力に合わせて、フリー関数を呼びます。
