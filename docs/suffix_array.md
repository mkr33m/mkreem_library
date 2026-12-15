---
title: suffix_array
documentation_of: //String/suffix_array.hpp
---

## 概要

接尾辞を辞書順に並べ、元の文字列での開始位置を返します。接尾辞そのものが必要なら、返された位置を `substr` に渡します。

## 使用例

```cpp
#include "String/suffix_array.hpp"

std::string s = "banana";
auto sa = suffix_array(s);          // {5, 3, 1, 0, 4, 2}
auto first = s.substr(sa.front());  // "a"
auto last = s.substr(sa.back());    // "nana"
```

## 仕様

```cpp
std::vector<int> suffix_array(const std::string& S);
```

$n=\lvert S\rvert$ とすると、返り値は $0,\ldots,n-1$ の置換です。空文字列なら空配列です。ダブリング中の添字とシフトが `int` の範囲に収まる必要があります。32 ビット `int` 環境では $n\le2^{30}$ を目安とし、初期の文字のキーの上限は $256$ に固定されているため 8 ビットバイトを前提とします。

長さ $2^b$ の接頭辞の順位を二つ組み合わせて長さ $2^{b+1}$ の順位を求めます。順位の組は二回の安定な計数ソートで比較します。文字種数を定数とすると時間 $O(1+n\log(n+1))$、出力を含む追加空間 $O(n+1)$ です。

## Verify

[AOJ ALDS1_14_D](https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ALDS1_14_D) で、接尾辞配列上の二分探索によるパターン検索に使っています（`tests/verify/rolling_hash/ALDS1_14_D.test.cpp`）。

## 内部の計数ソート

```cpp
namespace internal_suffix_array {
    void radix_sort(std::vector<int>& sa, const std::vector<int>& key, int maxv);
}
```

`sa` 内の添字 `x` を `key[x]` の昇順に安定ソートします。すべての添字は `key` の有効範囲にあり、キーは $[0,\mathrm{maxv}]$ に収まる必要があります。時間・追加空間は $O(\lvert \mathrm{sa}\rvert+\mathrm{maxv}+1)$ です。
