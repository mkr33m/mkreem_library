---
title: RollingHash
documentation_of: //String/RollingHash.hpp
---

## 概要

部分文字列を高速に比較します。区間のハッシュは `get`、二つの区間の最長共通接頭辞長は `LCP`、回文判定は `is_palindrome` を使います。

## 使用例

```cpp
#include "String/RollingHash.hpp"

RollingHash a("abacaba"), b("abacus");
bool equal = a.get(0, 3) == a.get(4, 7);  // true。"aba" 同士。
int common = a.LCP(b, 0, 7, 0, 6);        // 4。共通の "abac"。
bool palindrome = a.is_palindrome(0, 7); // true
```

## 操作早見表

$n$ は保持している文字列の長さです。

| 操作 | 仕様・制約 | 時間 |
| --- | --- | --- |
| `mul(a, b)` | $0\le a,b<P$ に対して $ab\bmod P$ を返します。 | $O(1)$ |
| `get(l, r)` | 元の文字列の $[l,r)$ のハッシュを返します。 | $O(1)$ |
| `get_rev(l, r)` | 反転済みの文字列における $[l,r)$ のハッシュを返します。 | $O(1)$ |
| `connect` | 同じ基数で得た二つのハッシュから、前半に後半を連結したハッシュを返します。後半の長さを $b$（引数 `back_len`）とし、$0\le b\le n$ とします。両ハッシュは $[0,P)$ に収まる必要があります。 | $O(1)$ |
| `rebuild(T)` | 元の文字列の末尾に `T` を追記し、逆順の表も全体について再構築します。新しい文字列にも構築時と同じ制約を適用します。 | $O(n+\lvert T\rvert+1)$ |
| `LCP` | 現在の $[l_1,r_1)$ と `T` の $[l_2,r_2)$ の最長共通接頭辞の長さを、ハッシュの二分探索で求めます。短い方の長さを $k$ とします。 | $O(\log(k+2))$ |
| `is_palindrome(l, r)` | 元の $[l,r)$ のハッシュと、その逆順に対応するハッシュを比較します。 | $O(1)$ |

## コンストラクタ

```cpp
RollingHash(const std::string& S);
```

$n=\lvert S\rvert$ とし、元の文字列と反転文字列の接頭辞ハッシュ、基数の累乗を構築します。時間・空間は $O(n+1)$ です。文字は `unsigned char` に変換した値で扱います。`n+1` が `int` に収まるようにします。下記の `ull` は `unsigned long long` の別名です。

## 操作

```cpp
static inline ull mul(ull a, ull b);
ull get(int l, int r) const;
ull get_rev(int l, int r) const;
ull connect(ull front_hash, ull back_hash, int back_len) const;
void rebuild(const std::string& T);
int LCP(const RollingHash& T, int l1, int r1, int l2, int r2) const;
bool is_palindrome(int l, int r) const;
```

区間は対応する文字列の長さ $n$ に対し $0\le l\le r\le n$ とします。空区間のハッシュは $0$ です。`rebuild` では新しい長さに比例する保持・作業空間を使い、他の操作の追加空間は $O(1)$ です。ハッシュが一致しても、衝突により文字列が異なる可能性があります。
