---
title: OnlineMP
documentation_of: //String/OnlineMP.hpp
---

## 概要

列の末尾に 1 要素ずつ追加しながら、今の列の失敗表と、最長の真の border、border の個数、最小周期、反復回数を保ちます。追加専用で、削除や巻き戻しはできません。要素は `==` で比較できればよく、文字種の制限や座標圧縮は要りません。

| 状況 | 使うもの |
| --- | --- |
| 末尾への追加だけ | `OnlineMP`（追加は償却 $O(1)$） |
| 末尾の削除や、記録した長さへの巻き戻しもある | [RollbackMP](https://mkr33m.github.io/mkreem_library/String/RollbackMP.hpp.html)（小さな固定の文字種が必要で、追加は $O(\Sigma)$） |
| 完成した列の失敗表だけ | [MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `MP(s)` |
| 固定パターンに本文を流して一致を数える | [MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `KMP::matcher()` |
| 完成した列の border を木として問い合わせる | [BorderTree](https://mkr33m.github.io/mkreem_library/String/BorderTree.hpp.html) |

`#include "String/OnlineMP.hpp"` で使えます。Z 配列が欲しいときは、[MP](https://mkr33m.github.io/mkreem_library/String/MP.hpp.html) の `mp_to_z` に `fail()` を渡します。

```cpp
template<class T = char>
class OnlineMP;
```

`OnlineMP mp(s)` と書くと、`s`（文字列、`std::vector<T>`、組み込み配列など）から `T` が推論されます。空から始めるときは `OnlineMP<int> mp;` のように型を指定します。

## 使用例

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/MP.hpp"
#include "String/OnlineMP.hpp"

void print(const std::vector<int>& v) {
    for (std::size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << '\n';
}

int main() {
    const std::string s = "abab";
    OnlineMP<char> mp;
    for (std::size_t i = 0; i < s.size(); ++i)
        std::cout << mp.push_back(s[i]) << (i + 1 < s.size() ? ' ' : '\n');   // 追加直後の最長の真の border

    std::cout << mp.size() << ' ' << mp.longest_border() << ' '
              << mp.border_count() << ' ' << mp.min_period() << '\n';
    print(mp.fail());                    // 失敗表。先頭は -1
    print(mp_to_z(mp.fail()));           // Z 配列
    std::cout << mp.repeat_count() << ' ' << mp.is_primitive() << '\n';

    mp.append("ab");                     // "ababab"
    std::cout << mp.longest_border() << ' ' << mp.repeat_count() << '\n';
    mp.clear();
    std::cout << mp.size() << ' ' << mp.longest_border() << ' '
              << mp.repeat_count() << ' ' << mp.is_primitive() << '\n';

    const int a[] = {1, 2, 1, 2, 1};     // 整数列（組み込み配列）
    OnlineMP v(a);                       // OnlineMP<int>
    std::cout << v.longest_border() << ' ' << v.border_count() << '\n';
}
```

結果です。

```text
0 0 1 2
4 2 1 2
-1 0 0 1 2
4 0 2 0
2 0
4 3
0 0 0 0
3 2
```

`abab` は `ab` を 2 回並べた列なので、`repeat_count()` は $2$、`is_primitive()` は偽です。`ababab` では $3$ になります。空の列では `repeat_count()` が $0$、`is_primitive()` が偽です。

## API

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `OnlineMP<T>()` | 空の列 | $O(1)$ |
| `OnlineMP(s)` | 列 `s` を順に追加した状態で作る | $O(\lvert s\rvert)$ |
| `push_back(x)` | 末尾に追加し、追加後の最長の真の border の長さを返す | 償却 $O(1)$ |
| `append(s)`、`append(first, last)` | 列、または範囲を順に `push_back` する。戻り値はない | 償却 $O(\text{個数})$ |
| `reserve(n)` | 長さ $n$ 分の領域を確保。$n<0$ または `INT_MAX` なら `std::length_error` | $O(n)$ |
| `clear()` | 空に戻す。確保した容量は残る | |
| `size()`、`empty()` | 長さ、空かどうか | $O(1)$ |
| `fail()` | 失敗表（`const std::vector<int>&`）。長さ `size() + 1`、`fail()[0] = -1`、`fail()[i]` は長さ $i$ の接頭辞の最長の真の border | $O(1)$ |
| `longest_border()` | 今の列の最長の真の border の長さ。空なら $0$ | $O(1)$ |
| `border_count()` | 長さ $1$ 以上の真の border の個数 | $O(1)$ |
| `min_period()` | `size() - longest_border()`。空なら $0$ | $O(1)$ |
| `repeat_count()` | 全体が $w^k$ と書ける最大の $k$。書けなければ $1$、空なら $0$ | $O(1)$ |
| `is_primitive()` | `repeat_count() == 1`。空は偽 | $O(1)$ |

追加した列そのものを読み出す関数はありません。必要なら、呼び出し側で別に持ちます。

## 前提と注意点

- 追加は償却 $O(1)$ です。1 回の `push_back` の最悪は $O(n)$ で（`a` を $n$ 個並べた後に `b` を追加するなど）、追加だけを繰り返す限り全体は $O(n)$ に収まります。削除を挟むとこの償却は成り立たないので、その用途には [RollbackMP](https://mkr33m.github.io/mkreem_library/String/RollbackMP.hpp.html) を使います。
- 長さは `INT_MAX - 1` までです。超える `push_back` や、`INT_MAX` 以上の長さの列を渡す構築は `std::length_error` です。
- `fail()` が返すベクター自体への参照は、`push_back`、`append`、`reserve`、`clear` の後も有効で、更新後の失敗表を指します。無効になりうるのは、その要素への参照、ポインタ、イテレータです。
- 空の列では `size() == 0`、`fail() == {-1}` で、`longest_border()`、`border_count()`、`min_period()`、`repeat_count()` は $0$、`is_primitive()` は偽です。
- 列として渡す `char` の配列（文字列リテラルを含む）は、最初の `'\0'` までを読みます。`'\0'` を含むバイト列は `std::string` か `std::string_view` で渡します。`char` 以外の組み込み配列は全要素を読みます。
- パターン検索にも使えます。空でないパターン $P$、区切り、本文の順に追加し、`push_back` が $\lvert P\rvert$ を返した位置が一致の末尾です。区切りは、本文だけでなく $P$ にも現れない値にします。たとえば $P$ が `@a`、区切りが `@`、本文が `a` だと、`@a@a` の最後の `push_back` が $2=\lvert P\rvert$ を返し、`a` に `@a` がないのに一致と誤判定します。本文だけを流すなら `KMP::matcher()` のほうが簡単です。

## 計算量

追加は償却 $O(1)$、問い合わせは $O(1)$、空間は $O(n)$（列、失敗表、border の個数）です。

## アルゴリズム

追加する要素 $x$ について、今の最長の border から失敗リンクをたどり、$x$ が続くものを探すと、新しい最長の border が求まります。border の個数は、最長の border の個数に $1$ を足して管理します（`count[i] = count[fail[i]] + 1`。`fail[i]` が $0$ なら $0$）。

## Verify

- [`tests/verify/mp/zalgorithm.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/mp/zalgorithm.test.cpp.html): [Library Checker Z Algorithm](https://judge.yosupo.jp/problem/zalgorithm)。文字列から作った `OnlineMP` の `fail()` を `mp_to_z` に渡し、Z 配列を出力します。

回帰テスト `tests/mp_online.cpp` は、失敗表、border の個数、最小周期、反復回数を、定義どおりの愚直な計算と比較します。入力は、長さ $10$ までの二値列の全列挙、`LLONG_MIN` や `LLONG_MAX` を含む整数列、`'\0'` や $255$ を含むバイト列です。
