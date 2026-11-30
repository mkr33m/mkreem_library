---
title: suffix_array
documentation_of: //String/suffix_array.hpp
---

## 概要

文字列の空接尾辞を除くすべての接尾辞を辞書順に並べ、その開始添字を返します。文字は `unsigned char` に変換したバイト値で比較します。

```cpp
std::vector<int> suffix_array(const std::string& S);
```

$n=|S|$ とすると、返り値は $0,\ldots,n-1$ の置換です。空文字列なら空配列です。ダブリング中の添字とシフトが `int` の範囲に収まる必要があります。32 ビット `int` 環境では $n\le2^{30}$ を目安とし、初期の文字のキーの上限は $256$ に固定されているため 8 ビットバイトを前提とします。

長さ $2^b$ の接頭辞の順位を二つ組み合わせて長さ $2^{b+1}$ の順位を求めます。順位の組は二回の安定な計数ソートで比較します。文字種数を定数とすると時間 $O(1+n\log(n+1))$、出力を含む追加空間 $O(n+1)$ です。

## 内部の計数ソート

```cpp
namespace internal_suffix_array {
    void radix_sort(std::vector<int>& sa, const std::vector<int>& key, int maxv);
}
```

`sa` 内の添字 `x` を `key[x]` の昇順に安定ソートします。すべての添字は `key` の有効範囲にあり、キーは $[0,\mathrm{maxv}]$ に収まる必要があります。時間・追加空間は $O(|\mathrm{sa}|+\mathrm{maxv}+1)$ です。

## 使用例

```cpp
auto sa = suffix_array("banana"); // {5, 3, 1, 0, 4, 2}
```
