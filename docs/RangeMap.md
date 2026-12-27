---
title: RangeMap
documentation_of: //DataStructure/RangeMap.hpp
---

## 概要

位置 $0,1,\dots,n-1$ のそれぞれに色（値）を持たせ、同じ色が続く極大な半開区間 $[l,r)$ の列として管理します。区間への色の一括代入、一点の色と、それを含む区間の取得、色ごとの合計の長さの取得ができます。使う領域と時間は $n$ ではなく区間の数で決まるので、$n$ が $10^{18}$ 程度でも使えます。

`assign(l, r, color)` は、色が実際に変わった位置の個数を返します。`assign(l, r, color, notify)` は、色が変わった部分だけを、元の色とともに左から `notify(l, r, old_color)` で通知します。これで「上書きされた区間の元の色を使って、別の集計を更新する」処理が書けます。

`#include "DataStructure/RangeMap.hpp"` で使えます（C++17 以上）。`RangeMap<Color, Index = long long>` で、`Color` は複製でき、`<` で比較できる型（`int`、`char`、`std::string`、`std::pair` など）、`Index` は `bool` 以外の整数型です。

| やりたいこと | 使うもの |
| --- | --- |
| 区間を同じ色で塗り、点の色、その点を含む同色の区間、色ごとの長さを求める | `RangeMap` |
| 区間を塗るとき、元の色ごとに何かを更新する（合計の更新、色ごとの別の集計など） | `RangeMap` の `assign` の `notify` |
| 位置が登録済みか否かだけを持つ。mex、$k$ 番目、集合演算、負の座標も必要 | [RangeSet](RangeSet.hpp.html) |
| 区間への代入と、任意の区間の和・最小値などの集約を、値で求める | [LazySegtree](LazySegtree.hpp.html) |

`RangeMap` の位置は $[0,n)$ だけです。`RangeSet` と違って、色の種類を区別できます。ただし、`rank`、`kth`、`mex` や集合演算はありません。

## 使用例

それぞれ `main` を含む独立したプログラムです。出力はコメントに示します。

### 区間の塗り替えと照会

```cpp
#include <iostream>
#include "DataStructure/RangeMap.hpp"

int main() {
    RangeMap<int> rm(10, 0);                          // [0, 10) がすべて色 0
    std::cout << rm.assign(2, 5, 7) << '\n';          // 3   位置 2, 3, 4 が 0 から 7 に変わる
    std::cout << rm.assign(4, 8, 7) << '\n';          // 3   位置 4 は元から 7。5, 6, 7 だけ変わる
    std::cout << rm.interval_count() << '\n';         // 3
    rm.for_each([](long long l, long long r, int c) {
        std::cout << '[' << l << ',' << r << ")=" << c << '\n';
    });
    // [0,2)=0
    // [2,8)=7
    // [8,10)=0
    auto s = rm.interval(5);
    std::cout << s.l << ' ' << s.r << ' ' << s.color << '\n';                             // 2 8 7
    std::cout << rm.get(9) << ' ' << rm.count(0) << ' ' << rm.count(7) << ' ' << rm.count(3) << '\n';  // 0 4 6 0
}
```

### 同色の塊を塗り替える（ABC380 E の形）

配列から作ると、隣り合う同じ色は 1 つの区間にまとまります。位置 `x` を含む同色の塊は `interval(x)` で求まり、`assign` で別の色に塗ると、隣と同じ色になった区間は自動で併合されます。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/RangeMap.hpp"

int main() {
    const std::vector<int> col = {1, 1, 2, 2, 2, 3};
    RangeMap<int> rm(col);                  // [0,2)=1  [2,5)=2  [5,6)=3
    auto s = rm.interval(3);                // 位置 3 を含む塊 [2,5) の色 2
    rm.assign(s.l, s.r, 1);                 // 色 1 に塗ると、左の [0,2) と併合される
    std::cout << rm.interval_count() << ' ' << rm.count(1) << ' ' << rm.count(2) << '\n';  // 2 5 0
}
```

### 元の色ごとに集計を更新する（notify）

位置ごとの値の合計を、区間の代入のたびに保ちます。`notify(b, e, old)` は、実際に値が変わった区間 $[b,e)$ とその元の値を、左から順に渡します。

```cpp
#include <iostream>
#include "DataStructure/RangeMap.hpp"

int main() {
    RangeMap<long long> rm(8, 0);   // 8 個の位置がすべて 0
    long long total = 0;            // 全位置の値の合計
    auto paint = [&](long long l, long long r, long long v) {
        rm.assign(l, r, v, [&](long long b, long long e, const long long& old) {
            std::cout << '[' << b << ',' << e << ") " << old << " -> " << v << '\n';
            total += (v - old) * (e - b);
        });
        std::cout << "total = " << total << '\n';
    };
    paint(1, 5, 3);
    paint(3, 7, 2);
    paint(0, 8, 2);   // [3,7) は元から 2 なので通知されない
}
```

結果です。2 回目の `paint(3, 7, 2)` の元は $[1,5)=3$ と $[5,8)=0$ なので、$[3,7)$ は $[3,5)$ と $[5,7)$ に分かれて通知されます。

```text
[1,5) 0 -> 3
total = 12
[3,5) 3 -> 2
[5,7) 0 -> 2
total = 14
[0,1) 0 -> 2
[1,3) 3 -> 2
[7,8) 0 -> 2
total = 16
```

## 操作一覧

$n$ は全体の長さ、$m$ は現在の区間の数（同色が隣り合わない極大な区間の数）です。同時に存在する色の種類は $m$ 以下なので、色の検索は $O(\log(m+1))$ です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `RangeMap<Color, Index> rm;` | 長さ 0 の空の列を作る | $O(1)$ |
| `RangeMap<Color, Index> rm(n, initial)` | 長さ `n`、全体が `initial` の列を作る。$n\ge0$。$n=0$ なら空 | $O(1)$ |
| `RangeMap<Color, Index> rm(a)` | `std::vector<Color>` の `a` から作る。連続する同色は 1 区間にまとめる | $O(n+m\log(m+1))$ |
| `size()`、`empty()` | 全体の長さ $n$（`Index`）、$n=0$ か | $O(1)$ |
| `interval_count()` | 区間の数 $m$（`std::size_t`） | $O(1)$ |
| `get(i)` | 位置 `i` の色（`Color`）。$0\le i<n$ | $O(\log(m+1))$ |
| `interval(i)` | 位置 `i` を含む極大な区間を `Interval{l, r, color}` で返す。$[l,r)$ は半開区間。$0\le i<n$ | $O(\log(m+1))$ |
| `count(color)` | その色の位置の個数（`Index`）。存在しなければ 0 | $O(\log(m+1))$ |
| `for_each(visit)` | 全区間を左から `visit(l, r, color)` で渡す | $O(m)$ |
| `assign(l, r, color)` | $[l,r)$ を `color` にして、色が変わった位置の個数（`Index`）を返す。$0\le l\le r\le n$。`l == r` なら 0 | 償却 $O(\log(m+2))$ |
| `assign(l, r, color, notify)` | 上と同じ。色が変わった部分だけを左から `notify(l, r, old_color)` で通知する | 償却 $O(\log(m+2))$（`notify` の 1 回の呼び出しが $O(1)$ の場合。通知の呼び出しを含む） |

`Interval` は `struct Interval { Index l, r; Color color; }` です。`notify` の引数は `(Index, Index, const Color&)` の形です。

## 制約・計算量・注意点

- 位置と区間は半開区間 $[l,r)$ で、添字は 0 始まりです。`get`、`interval`、`assign` の範囲外の指定は `assert` で検出します。`-DNDEBUG` を付けると検査されず、未定義動作です。空の列には `get`、`interval` を使えません。
- `Index` が符号付きで $n<0$ のときは `std::invalid_argument`、`std::vector` の長さが `Index` の最大値を超えるときは `std::length_error` を投げます。
- 色は `<` だけで比較し、`!(a < b) && !(b < a)` なら同じ色として扱います。`==` は使いません。`<` が狭義弱順序になる型にしてください。
- 隣り合う同色の区間は常に併合されます。`interval(i)` の $l$、$r$ は、その色が続く範囲いっぱいです。`assign` で塗った区間が隣と同じ色なら、隣の区間と 1 つになります。
- **`notify` の条件**: `notify` は `assign` の途中で呼ばれます。その中で同じ `RangeMap` を操作しないでください。また、例外を送出しないでください。通知されるのは、色が実際に変わった部分だけです。すでに `color` だった部分は通知されず、通知された長さの合計が戻り値になります。通知される区間は、元の区間を $[l,r)$ で切ったもので、重ならず、昇順です。
- 何も変わらない `assign` は、何も通知せず 0 を返します。
- `assign` の戻り値と `count` の型は `Index` です。長さが `Index` に収まれば、これらが溢れることはありません。既定の `long long` で、$n$ が $10^{18}$ 程度でも使えます。
- 保持空間は $O(m)$ です。$n$ の大きさは領域に関係しません。`RangeMap<int> huge(LLONG_MAX, 2)` のような使い方もできます。

### 償却計算量

`assign` は、$[l,r)$ の両端で区間を分割し、中の区間を消して 1 つの区間にまとめます。分割で増える区間は高々 2 個、中にあった区間は 1 個を除いてすべて消えます。そのため、`assign` が重なる区間の数 $t$ に比例して $O((t+1)\log(m+2))$ かかっても、操作列全体で見ると、初期の区間数を $m_0$、`assign` の回数を $q$ として $O((m_0+q)\log(m_0+q+2))$ です。1 回の `assign` は、重なる区間が多ければ重く、その分だけ後の操作は軽くなります。`notify` は、色が変わる区間ごとに 1 回ずつ呼ばれます。たとえば、色が交互に並ぶ配列から作った直後に全体を 1 色で塗ると、その 1 回は $O(m\log(m+1))$ かかります。

何も変わらない `assign` は、区間を分割する前に判定するので、$O(\log(m+1))$ で終わります。

### RangeSet との使い分け

`RangeSet` は、整数の集合を（登録済み、未登録）の 2 状態で持ちます。色を区別せず、負の座標も扱えます。ただし半開区間で登録するので、`T` の最大値は区間の右端にだけ使え、その位置自体は登録できません。mex、順位、$k$ 番目の登録値、集合演算が使えます。`RangeMap` は、$[0,n)$ の各位置の色を持ち、塗り替える前の色と、色ごとの長さが分かります。単に塗る・消す・調べるだけなら `RangeSet` で足り、「元の色で何かを更新する」「色ごとの個数を求める」なら `RangeMap` です。色が 2 種類だけでも、`RangeMap` には mex や順位の検索はありません。

## Verify

- [AtCoder ABC380 E](https://atcoder.jp/contests/abc380/tasks/abc380_e): 同色の塊を `interval` で求めて `assign` で塗り替え、色ごとの個数を `count` で出力（`tests/verify/contest_array/abc380_e.test.cpp`）

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。`tests/contest_array.cpp` は、`n` が 0 から 42 までの配列について、`assign`、`notify` の通知、`count`、`for_each`、`interval`、`get` を、配列を直接書き換えた結果と乱択で比べます。`RangeMap<int> huge(LLONG_MAX, 2)` の巨大な $n$ も確認します。
