---
title: RollingHash
documentation_of: //String/RollingHash.hpp
---

## 概要

法 $P=2^{61}-1$ の多項式ハッシュで、部分文字列や逆順の部分文字列を比較します。同一プロセス内のインスタンスは、初回構築時に選ばれた基数 $B$ を共有します。

## コンストラクタ

```cpp
RollingHash(const std::string& S);
```

$n=|S|$ とし、元の文字列と反転文字列の接頭辞ハッシュ、基数の累乗を構築します。時間・空間は $O(n+1)$ です。文字は `char` として非負な値に限り、`n+1` が `int` に収まるようにします。符号付き `char` の環境で負になるバイトを渡すと、加算時の符号なし変換で正しい剰余が得られないことがあります。下記の `ull` は `unsigned long long` の別名です。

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

| 操作 | 仕様・制約 | 時間 |
| --- | --- | --- |
| `mul(a, b)` | $0\le a,b<P$ に対して $ab\bmod P$ を返します。 | $O(1)$ |
| `get(l, r)` | 元の文字列の $[l,r)$ のハッシュを返します。 | $O(1)$ |
| `get_rev(l, r)` | 反転済みの文字列における $[l,r)$ のハッシュを返します。 | $O(1)$ |
| `connect` | 同じ基数で得た二つのハッシュから、前半に後半を連結したハッシュを返します。`back_len` は後半の長さで、$0\le\mathrm{back\_len}\le n$ とします。両ハッシュは $[0,P)$ に収まる必要があります。 | $O(1)$ |
| `rebuild(T)` | 元の文字列の末尾に `T` を追記し、逆順の表も全体について再構築します。新しい文字列にも構築時と同じ制約を適用します。 | $O(n+|T|+1)$ |
| `LCP` | 現在の $[l_1,r_1)$ と `T` の $[l_2,r_2)$ の最長共通接頭辞の長さを、ハッシュの二分探索で求めます。短い方の長さ $k$ について $2k+2$ が `int` に収まる必要があります。 | $O(\log(k+2))$ |
| `is_palindrome(l, r)` | 元の $[l,r)$ のハッシュと、その逆順に対応するハッシュを比較します。 | $O(1)$ |

区間は対応する文字列の長さ $n$ に対し $0\le l\le r\le n$ とします。空区間のハッシュは $0$ です。`rebuild` では新しい長さに比例する保持・作業空間を使い、他の操作の追加空間は $O(1)$ です。ハッシュが一致しても、衝突により文字列が異なる可能性があります。
