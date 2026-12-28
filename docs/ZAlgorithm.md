---
title: Z Algorithm
documentation_of: //String/ZAlgorithm.hpp
---

## 概要

列 $s$ の各位置 $i$ について、$s$ と接尾辞 $s[i..)$ の最長共通接頭辞 (LCP) の長さを $O(n)$ で求めます。`#include "String/ZAlgorithm.hpp"` で使え、C++17 以降が必要です。

| やりたいこと | 使うもの |
| --- | --- |
| 1 本の列 $s$ の Z 配列 | `z_algorithm(s)` |
| パターンと本文の各位置との LCP、出現位置の列挙 | `z_algorithm(pattern, text)`。区切り文字を挟んで連結する必要はない |
| すでにある MP の失敗表を Z 配列にしたい | [MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `mp_to_z` |

どちらも `std::vector<int>` を返す自由関数です。

## 使用例

### 基本

`z_algorithm(s)` は `z[i] = LCP(s, s[i..))` です。`z[0]` は $n$ で、ACL の `z_algorithm` と同じ結果です。`z_algorithm(pattern, text)` は、`text` の各位置 `i` について `LCP(pattern, text[i..))` を返します。結果の長さは `text` の長さ、引数の順序はパターン、本文です。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/ZAlgorithm.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    print(z_algorithm("ababa"));
    print(z_algorithm("aba", "ababa"));
    print(z_algorithm("abab", "abaab"));         // パターンの途中で一致が切れる位置もある
    print(z_algorithm("ababab", "abab"));        // パターンが本文より長い

    // 出現判定: z[i] がパターンの長さに等しい位置
    const std::string pattern = "aba", text = "ababa";
    const std::vector<int> z = z_algorithm(pattern, text);
    std::vector<int> pos;
    for (int i = 0; i < int(z.size()); ++i) {
        if (z[i] == int(pattern.size())) pos.push_back(i);
    }
    print(pos);
}
```

結果です。

```text
5 0 3 0 1
3 0 3 0 1
3 0 1 2 0
4 0 2 0
0 2
```

`z[i]` はパターンの長さを超えないので、`z[i] == pattern.size()` が出現の判定になります。パターンが本文より長いときは、どの位置でも成り立ちません。

### 文字列以外の列と空の列

要素が `==` で比べられれば、整数列などもそのまま渡せます。パターンと本文の型が違ってもかまいません。

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/ZAlgorithm.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    const std::vector<int> v = {1, 2, 1, 2, 1};
    const std::vector<int> w = {1, 2, 1};
    print(z_algorithm(v));
    print(z_algorithm(w, v));

    const int a[] = {7, 7, 8, 7};                // char 以外の配列は全体を読む
    print(z_algorithm(a));

    print(z_algorithm(""));                      // 空の列は空
    print(z_algorithm("", "abc"));               // 空のパターンは 0 が n 個
    print(z_algorithm("abc", ""));               // 空の本文は空

    print(z_algorithm("a\0a"));                  // リテラルは最初の '\0' まで
    print(z_algorithm(std::string("a\0a", 3)));  // '\0' を含む列は std::string で
}
```

結果です。空の列を表示した行は空行になります。

```text
5 0 3 0 1
3 0 3 0 1
4 1 0 1

0 0 0

1
3 0 1
```

## API

| 関数 | 内容 |
| --- | --- |
| `z_algorithm(s)` | 長さ $n$ の `std::vector<int>`。`z[i] = LCP(s, s[i..))`。$n\ge1$ なら `z[0] = n`、$n=0$ なら空 |
| `z_algorithm(pattern, text)` | 長さ $n$（`text` の長さ）の `std::vector<int>`。`z[i] = LCP(pattern, text[i..))`。`z[i]` は $\min(m,\,n-i)$ 以下 |

$m$ は `pattern` の長さです。`z_algorithm(s)` は `z_algorithm(s, s)` と同じ値を返しますが、作業領域が少なくて済みます。

## 入力

`String/detail/sequence_view.hpp` の規則で、次の列を受け取ります。2 引数の版では、パターンと本文に別々の型を渡せます。

| 渡すもの | 読まれ方 |
| --- | --- |
| `std::string`、`std::string_view` | 文字列。`'\0'` を含んでもよく、長さは `size()` |
| `const char*`、文字列リテラル、`char` の配列 | 最初の `'\0'` まで。`char` の配列は、`'\0'` がなければ配列の末尾まで |
| `std::vector<T>` | `size()` 個の要素。`std::vector<char>` や `std::vector<bool>` も同様 |
| `int a[5]` など `char` 以外の配列、`std::array<T, N>` | 配列全体。`'\0'` では切らない |
| `std::size` と `operator[]` を持つ列 | `size()` 個の要素 |

- 各列の長さは `INT_MAX` 未満です。以上のときは `std::length_error` を投げます。2 引数の版では、パターンが本文より長くても、パターンの長さがこの条件を満たす必要があります。
- 長さの取得は、`std::string`、`std::string_view`、`std::vector` などでは $O(1)$ です。`const char*`、文字列リテラル、`char` の配列では、`'\0'` を探す走査になります。
- `'\0'` を含む列は、`std::string` や、長さを指定した `std::string_view` で渡します。
- 添字アクセスと要素の `==` は、ともに $O(1)$ を仮定します。
- 要素の比較は `==` だけを使います。`==` は、同じ列の要素どうしだけでなく、パターンと本文の要素の間でも、反射律・対称律・推移律を満たす同値関係であることを仮定します。浮動小数点の `NaN` のように、自分自身と等しくない値は渡せません。

## 空入力

| 入力 | 結果 |
| --- | --- |
| `z_algorithm(s)` で `s` が空 | 空の `std::vector<int>` |
| `z_algorithm(pattern, text)` で `pattern` が空 | `text` の長さ $n$ 個の $0$ |
| `z_algorithm(pattern, text)` で `text` が空 | 空の `std::vector<int>` |

空のパターンは、どの位置でも長さ $0$ で一致します。`z[i] == pattern.size()` は全位置で成り立ちますが、結果は $n$ 個なので、末尾の位置 $n$ は含まれません。

## 計算量

| 処理 | 時間 | 返り値以外の作業領域 |
| --- | --- | --- |
| `z_algorithm(s)` | $O(n)$ | $O(1)$ |
| `z_algorithm(pattern, text)` | $O(n+\min(m,n))$ | $O(\min(m,n))$ |

- 表の時間は、添字アクセスと要素の `==` がともに $O(1)$ であるときの値です。
- 2 引数の版は、パターンのうち先頭の $\min(m,n)$ 要素だけを使います。これより後ろは、本文の長さを超えるので結果に影響しません。
- 2 引数の版の時間は、列の長さを定数時間で取得できるときの値です。`const char*` や `char` の配列では、`'\0'` を探す $O(m)$ や $O(n)$ の走査が別に加わります。
- 返り値の領域 $O(n)$ は別です。2 引数の版は、パターン側の Z 配列（長さ $\min(m,n)$）を一時的に作ります。

## 注意点

- 引数の順序は `z_algorithm(pattern, text)` です。結果の添字は `text` の位置です。パターンの位置ではありません。
- 番兵は不要です。`pattern + 区切り + text` のように連結すると、区切りになる要素が必要で、連結した列の分だけ領域も増えます。
- 要素の型が違う列の比較は、その型の `==` の結果そのままです。たとえば `char(255)` と `unsigned char` の `255` は、`char` が符号付きの環境では整数に変換した値が異なるので等しくなりません。`-funsigned-char` などで `char` が符号なしなら等しくなります。

### MP との使い分け

[MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `mp_to_z(fail)` は、`MP(s)` や `KMP`、`OnlineMP` の失敗表から、その列自身の Z 配列を作る変換です。すでに失敗表を持っていて、Z 配列も欲しいときに使います。逆向きは `z_to_mp` です。`mp_to_z` には、ある列から作られた妥当な失敗表を渡してください。

`z_algorithm` は、列を直接読んで Z 配列を求めます。失敗表を作る必要はなく、列自身だけでなく別の本文との LCP も求められます。`mp_to_z` にこの用途はありません。

## アルゴリズム

使うのはパターンの先頭 $m_0=\min(m,n)$ 要素だけです。以下、$p$ はこの長さ $m_0$ の部分を指します。$p$ をまず自分自身と比べて、$p$ の Z 配列 $z_p$ を作ります。`z_algorithm(s)` は、この Z 配列がそのまま答えです。

次に本文 $t$ を左から見ます。位置 $i$ で $p[0..k)$ と $t[i..i+k)$ が一致して、これが位置 $i$ の LCP $k$ だとします。$0<d<k$ の位置 $i+d$ では、$t[i+d..i+k)=p[d..k)$ なので、$p$ の接頭辞との一致は $p$ 自身の $z_p[d]$ から分かります。$t$ と $p$ を最初から比べ直す必要はありません。

- $i+k=n$（本文の末尾まで一致）: 位置 $i+d$ の LCP は、すべて $\min(z_p[d],\,k-d)$ で確定します。
- $k=m_0$（パターンの末尾まで一致）で本文に続きがある: $z_p[d]\le k-d$ なので、$z_p[d]<k-d$ なら LCP は $z_p[d]$ で確定します。$z_p[d]=k-d$ のときだけ、$t[i+k]$ と $p[k-d]$ の比較から再開して、一致を右へ伸ばします。$p[k]$ は存在しないので参照しません。
- $i+k<n$ かつ $k<m_0$（本文にもパターンにも次の要素があり、$t[i+k]\ne p[k]$）: 次の 3 通りです。
  - $z_p[d]<k-d$: $p[d..)$ と $p$ は $[d,k)$ の中で切れるので、LCP は $z_p[d]$ です。
  - $z_p[d]>k-d$: $p[k-d]=p[k]$ で、$t[i+k]\ne p[k]$ なので $t[i+k]\ne p[k-d]$ です。LCP は $k-d$ です。
  - $z_p[d]=k-d$: $p[k-d]\ne p[k]$ しか分からないので、$t[i+k]$ と $p[k-d]$ を比べて、一致を右へ伸ばします。

線形時間は、基本の逐次処理について次のように示せます。一致している区間の右端 $i+k$ は左へ戻りません。再開後の比較は、一致すれば右端が進み、不一致なら位置 $i$ が進みます。したがって、位置 $i$ の 1 回の処理につき、不一致の比較は高々 1 回です。位置 $i$ は $n$ 回しか進まず、右端も高々 $n$ なので、比較は全体で $O(n)$ です。$z_p$ の構築は $O(m_0)$ なので、合計は $O(n+\min(m,n))$ です。

実装は一部の列の型で、固定幅（8 バイトや SSE2 の 16 バイト）の比較を並列に行います。これは 1 回の比較で進める幅が定数倍になるだけで、オーダーは変わりません。

`z_algorithm(s)` は、$p=t=s$ で同じ処理を行い、$z_p$ に作成中の答えそのものを使います。参照する $z_p[d]$ は、すでに書き込んだ値だけです。そのため、別の作業領域は不要です。

## Verify

- [`tests/verify/z_algorithm/zalgorithm.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/z_algorithm/zalgorithm.test.cpp.html): [Library Checker Z Algorithm](https://judge.yosupo.jp/problem/zalgorithm)。`std::string` を読み、`z_algorithm(s)` の結果を出力します。

回帰テスト `tests/z_algorithm.cpp` は、`z_algorithm(s)` と `z_algorithm(pattern, text)` を愚直な定義と比較します。入力は、`'\0'` や `0xff` を含む文字列、二値文字列の全列挙、乱択、周期的な長い列、`vector<int>`・`vector<bool>`・`array<double, N>` などです。長さが `INT_MAX` の列では `std::length_error` を確認します。また、`MP.hpp` の `mp_to_z`、`z_to_mp` との往復も調べます。
