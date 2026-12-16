---
title: ZobristHash
documentation_of: //Others/ZobristHash.hpp
---

## 概要

各値にランダムなハッシュを割り当て、接頭辞に現れる集合や多重集合を高速に比較します。重複を無視するなら `hash_pref_xor`、出現回数も区別するなら `hash_pref_sum` です。

## 使用例

```cpp
#include "Others/ZobristHash.hpp"

std::vector<int> a{1, 2, 1}, b{2, 1};
ZobristHash<int> hash(a, b);  // 比較する両方の配列を登録。
auto pa = hash.hash_pref_xor(a);
auto pb = hash.hash_pref_xor(b);
bool same_set = pa[3] == pb[2];  // true。どちらも集合 {1, 2}。
auto sums = hash.hash_pref_sum(a);
auto middle_hash = sums[2] - sums[1];  // 区間 [1,2) のハッシュ。
```

## 仕様

```cpp
template <typename T>
struct ZobristHash;
```

## コンストラクタと操作

```cpp
template <typename... Args>
ZobristHash(const Args&... vecs);
int val(const T& e);
std::vector<ll> hash_pref_xor(const std::vector<T>& vec);
std::vector<ll> hash_pref_sum(const std::vector<T>& vec);
```

コンストラクタは `vecs` の全要素を集めて昇順に並べ、重複を取り除いて割り当てます。`T` は `<` と `==` が整合する型とし、各引数は要素を `T` としてコピーできる反復可能なコンテナです。総要素数 $A$、異なる値の数 $U$ に対し時間 $O(1+A\log(A+1))$、保持空間 $O(U)$、構築時の追加空間 $O(A+1)$ です。

- `val(e)` は登録値 `e` のハッシュを返します。$O(\log(U+2))$ 時間です。
- `hash_pref_xor(vec)` は接頭辞ごとに異なる値のハッシュの XOR を返します。同じ値の二回目以降の出現は無視されます。任意区間の集合ハッシュを二つの接頭辞の XOR で求めることはできません。`std::hash<T>` と等値比較が必要です。
- `hash_pref_sum(vec)` は接頭辞ごとに各出現のハッシュを `ll` で加算した値を返します。差分は区間の多重集合に対するハッシュとして使えます。

各値のハッシュは、`std::random_device` で初期化した `std::mt19937` と `std::uniform_int_distribution<int>` により、$[0,2^{31}-1]$ から値ごとに独立に割り当てます。実行ごとに異なる値になることは保証されず、衝突は確率的に起こり得ます。値が 31 ビットなので、大量の比較を行う提出では偽陽性の確率に注意してください。`val` は未登録の値を `assert` で検出します。`NDEBUG` では検出されず、未登録値に 0 が割り当てられます。

両接頭辞関数は、全要素が事前登録済みで `vec.size()+1` が `int` に収まることを前提とします。返り値の長さは $n+1$（$n=\lvert \mathrm{vec}\rvert$）で、先頭は $0$、添字 $i$ は半開区間 $[0,i)$ を表します。両方とも出力を含む追加空間 $O(n+1)$ です。`hash_pref_sum` は $O(1+n\log(U+2))$ 時間、`hash_pref_xor` は通常のハッシュテーブル操作を平均 $O(1)$ として $O(1+n\log(U+2))$ 時間で、最悪時にはハッシュテーブル操作が一回 $O(n)$ かかり得ます。比較する値には同じ割り当てを使います。
