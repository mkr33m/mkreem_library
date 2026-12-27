---
title: OccurrenceIndex
documentation_of: //Algorithm/OccurrenceIndex.hpp
---

## 概要

更新のない列について、値ごとの出現位置をまとめて持ち、等しい値に関する次の問い合わせに答える索引です。

- 区間 $[l, r)$ にある値 $x$ の個数
- 位置 $i$ 以上で最初の、または $i$ 以下で最後の $x$ の位置
- $x$ の $k$ 番目の出現位置（列全体で、または区間の中で）

`#include "Algorithm/OccurrenceIndex.hpp"` で使え、C++17 以降が必要です。[Array](https://mkr33m.github.io/mkreem_library/Algorithm/Array.hpp.html) の `Algorithm/Array.hpp` もこのヘッダを include するので、`Array.hpp` だけを include しても使えます。値の座標圧縮に [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) を使うため、`compress` なども一緒に使えます。

添字、出現順、$k$ はすべて $0$ 始まりで、区間は半開区間 $[l, r)$ です。位置を返す操作（`next`、`prev`、`kth`）は、見つからないとき $-1$ を返します。個数を返す操作は $0$、`contains` は `false` です。構築後に列を更新することはできません。

## 使用例

`OccurrenceIndex idx(a)` で `std::vector<int>` から索引を作ります。`T` は `a` の `value_type` から `int` に決まります。

```cpp
#include <iostream>
#include <vector>
#include "Algorithm/OccurrenceIndex.hpp"

int main() {
    //                    0  1  2  3  4  5  6  7
    std::vector<int> a = {3, 1, 3, 2, 1, 3, 1, 3};
    const OccurrenceIndex idx(a);                    // OccurrenceIndex<int>

    std::cout << idx.count(3) << '\n';               // 4   値 3 は添字 0, 2, 5, 7 の 4 個
    std::cout << idx.count(1, 6, 3) << '\n';         // 2   [1, 6) にある 3 は添字 2, 5
    std::cout << idx.next(3, 3) << '\n';             // 5   添字 3 以上で最初の 3
    std::cout << idx.prev(4, 1) << '\n';             // 4   添字 4 以下で最後の 1（4 を含む）
    std::cout << idx.kth(3, 2) << '\n';              // 5   3 の 0 始まりで 2 番目
    std::cout << idx.kth(1, 6, 3, 1) << ' '          // 5   [1, 6) にある 3 のうち 1 番目
              << idx.kth(1, 6, 3, 2) << '\n';        // -1  [1, 6) に 3 は 2 個しかない
    std::cout << idx.count(9) << ' ' << idx.next(0, 9) << '\n';  // 0 -1  9 は列にない

    const auto pos = idx.positions(1);               // 1 の出現位置 1, 4, 6 のビュー
    std::cout << pos.size() << ' ' << pos[2] << ' ' << pos.rank(5) << '\n';  // 3 6 2
    std::cout << "pos:";
    for (int i : pos) std::cout << ' ' << i;
    std::cout << '\n';
}
```

結果です。

```text
4
2
5
4
5
5 -1
0 -1
3 6 2
pos: 1 4 6
```

## API

### 構築

`Sequence` は `std::vector<T>`、`std::array<T, N>`、`std::string` のように、`value_type`、`size()`、`operator[]`、`begin()`、`end()` を持つ列です。`value_type` は `T` と同じ型でなければなりません。構築が終われば索引は `a` を参照しないので、あとから `a` を変更・破棄しても影響しません。

| 操作 | 内容 |
| --- | --- |
| `OccurrenceIndex<T> idx;` | 空の索引。`size() == 0` |
| `OccurrenceIndex idx(a);` | `a` から構築する。`explicit`。`T` は `a` の `value_type` から決まる |
| `idx.build(a)` | `a` から作り直す。以前に取った `positions` のビューは使えなくなる |
| `idx.size()` | 構築した列の長さ $n$。異なる値の個数ではない |
| `idx.empty()` | `size() == 0` |

### 索引への問い合わせ

`x` は `const T&` です。区間を取る操作の $l, r$ は $0\le l\le r\le n$ を満たす必要があります。

| 操作 | 戻り値 |
| --- | --- |
| `idx.count(x)` | `x` の個数 |
| `idx.count(l, r, x)` | `[l, r)` にある `x` の個数 |
| `idx.rank(r, x)` | `[0, r)` にある `x` の個数。`r` が $0$ 以下なら $0$、$n$ 以上なら `count(x)` に丸める |
| `idx.contains(x)` | `x` が列にあるか（`count(x) != 0`） |
| `idx.contains(l, r, x)` | `[l, r)` に `x` があるか |
| `idx.next(i, x)` | `i` 以上で最小の `x` の位置。なければ $-1$ |
| `idx.prev(i, x)` | `i` 以下で最大の `x` の位置。なければ $-1$ |
| `idx.kth(x, k)` | `x` の出現位置を昇順に並べた $k$ 番目（$0$ 始まり）。$k<0$ や個数以上なら $-1$ |
| `idx.kth(l, r, x, k)` | `[l, r)` にある `x` を昇順に並べた $k$ 番目（$0$ 始まり）の、元の列での添字。なければ $-1$ |
| `idx.positions(x)` | `x` の出現位置のビュー（次節）。`x` が列になければ空のビュー |

`rank`、`next`、`prev` の `i`、`r` は、負の値や $n$ 以上でも `assert` に失敗せず、上の規則で扱われます。`next(i, x)` と `prev(i, x)` は `i` 自身が `x` ならそれを返します。`kth(l, r, x, k)` が返すのは区間の先頭からの相対位置ではなく、元の列の添字です。

### ビュー `positions(x)`

型は `OccurrenceIndex<T>::Positions` で、`auto` で受け取ります。同じ `x` に何度も問い合わせるときは、1 回だけ取って使うと、値から位置列を探す手間を省けます。

| 操作 | 内容 |
| --- | --- |
| `size()`、`empty()` | 出現回数 $m$、$m=0$ か |
| `begin()`、`end()` | 位置を昇順に並べた連続領域（`const int*`）。範囲 for や `<algorithm>` にそのまま渡せる |
| `p[k]` | $k$ 番目の位置。$0\le k<m$（`assert`） |
| `p.kth(k)` | `p[k]` と同じ。範囲外なら $-1$ |
| `p.rank(r)`、`p.next(i)`、`p.prev(i)`、`p.count(l, r)`、`p.kth(l, r, k)` | 索引の同名の操作から `x` を除いたものと同じ |

ビューは位置列を指すだけで、コピーを持ちません。元の索引を破棄・`build`・代入したあとは使えません。一時的な索引からは取れず、`OccurrenceIndex(a).positions(x)` はコンパイルエラーです。`x` が列になければ、`size() == 0` で `begin() == end()` のビューになります。

## 前提と制約

| 対象 | 条件 | 外れたとき |
| --- | --- | --- |
| 構築 | `Sequence::value_type` が `T` と同じ型 | コンパイルエラー（`static_assert`） |
| 構築 | 列の長さが `INT_MAX` 以下 | `assert` のみ。`NDEBUG` では未定義動作 |
| `count(l, r, ...)`、`kth(l, r, ...)`、`contains(l, r, x)`、ビューの `count`、`kth(l, r, k)` | $0\le l\le r\le n$ | `assert` のみ。`x` が列になくても検査される。`NDEBUG` では結果は保証されない |
| `p[k]` | $0\le k<m$ | `assert` のみ。範囲外を許すなら `p.kth(k)` |

比較の前提は型によって違います。

- `T` が 64 bit 以下の整数なら、値の比較は組み込みの `==` と `<` です。
- それ以外の型は、コピーできて、`operator<` が狭義弱順序であることが必要です。`operator==` は使わず、$x$ と $y$ が等しいとは `!(x < y) && !(y < x)` のことです。`<` が一部のメンバーだけを比べる構造体なら、残りのメンバーが違っても同じ値として数えられます。

空の索引（`OccurrenceIndex<T> idx;` や空の列からの構築）では、`count`、`rank` は $0$、`contains` は `false`、`next`、`prev`、`kth` は $-1$、`positions(x)` は空のビューです。区間を取る操作は $l=r=0$ だけが条件を満たします。

## 計算量

$n$ を列の長さ、$D$ を異なる値の個数、$m$ を問い合わせる値の出現数とします。値を引数に取る問い合わせは、値から位置列を探す「キー検索」と、その位置列の中での「位置検索」の和です。位置検索が要るのは `rank`、`next`、`prev`、`count(l, r, x)`、`kth(l, r, x, k)`、`contains(l, r, x)` です。`count(x)`、`contains(x)`、`kth(x, k)`、`positions(x)` はキー検索だけで済みます。キー検索は $O(1)$ のことも、座標圧縮では $O(\log D)$ 回の比較のこともあります。位置検索の時間は出現数 $m$ で決まります。空間は $O(n)$ です。

### キー検索と構築

| 方式 | 使われるとき | 構築 | 1 回の検索 |
| --- | --- | --- | --- |
| 直接参照 | `char` など 1 バイトの整数は常に。それ以外の 64 bit 以下の整数は、全要素が同じか、最大値と最小値の差 $\mathrm{span}$ が $\mathrm{span}<2n$ かつ $\mathrm{span}<$ `INT_MAX` | $O(n)$（1 バイトの整数は値域の大きさ分も加わる） | $O(1)$ |
| ハッシュ | 64 bit 以下の整数（1 バイトを除く）で、上以外 | 表に収まれば $O(n)$ 程度 | 探索長が 64 以下なので $O(1)$ |
| 座標圧縮とキーの二分探索 | 一般の型。ハッシュが最終の $2n$ スロットでも失敗した整数も | `compress` と同じ。$O(n\log n)$（整列済みなら $O(n)$、整数で $n\ge1024$ なら基数ソート） | $O(\log D)$ 回の `T` の比較 |

- ハッシュは線形探索で、探索長は 64 までです。ハッシュ関数は固定で、乱数は使いません。
- 検索で 64 回探して見つからなければ、その値はないと判定します。構築時に入れた値は必ず 64 回以内で見つかるためです。
- $n\le2048$ のときは $2n$ スロットの表を作ります。$n>2048$ のときは、まず 4096 スロットの小さな表を試します。異なる値が 2048 種類を超えるか、ある値が 64 スロット以内に入らなければ、この表は失敗です。2048 種類以下でも衝突で失敗することがあります。失敗したら $2n$ スロットで作り直します。
- $2n$ スロットの表でも、ある値が 64 スロット以内に入らなければ、ハッシュを捨てて座標圧縮に切り替えます。このとき初めて圧縮になるので、衝突を集中させた入力でも構築が二次時間になりません。
- 座標圧縮の構築と検索の比較は `operator<` で行います。`std::string` などでは 1 回の比較が文字列の長さに比例するので、構築も検索もそのぶん重くなります。

### 位置検索

位置検索の中心は `rank(r)`（$r$ 未満の位置の個数）で、`next`、`prev`、`kth(l, r, ...)`、`contains(l, r, x)` は `rank` を 1 回、`count(l, r, ...)` は 2 回分の探索をします。下の表は上から順に当てはまるものを選びます。

| 出現数 $m$ | 補助構造 | `rank` の時間 |
| --- | --- | --- |
| $m=0$ | なし | $O(1)$（$0$） |
| $m=n$（全要素が同じ） | なし。$[0, n]$ に丸めた $r$ をそのまま返す | $O(1)$ |
| $1\le m<64$ | なし。位置列全体を二分探索 | $O(\log m)$ |
| $m\ge64$ かつ $m\ge\lceil n/64\rceil$（頻出） | $n$ ビットのビット列と、64 位置ごとの累積個数 | $O(1)$。累積個数と、端のワードの popcount の和 |
| $64\le m<\lceil n/64\rceil$（中頻度） | 位置の範囲を $m$ と同程度の個数の区画に分けた先頭の表 | 該当する区画の中だけを二分探索。位置が一部の区画に偏ると最悪 $O(\log m)$ |

補助構造は、頻出の値が高々 64 種類で、中頻度の表の大きさが出現数と同程度なので、空間も構築時間も $O(n)$ しか増えません。`positions(x)`、`count(x)`、`contains(x)`、`kth(x, k)` は、キー検索のほかは $O(1)$ で、位置検索は要りません。ビューの `size()`、`p[k]`、`p.kth(k)` は $O(1)$ で、ビューから呼ぶ操作にはキー検索がありません。

## 使い分け

静的な列で、等しい値に関する問い合わせを何度も解くときの選び方です。

| 目的 | 使うもの |
| --- | --- |
| 区間の `x` の個数、`x` の前後・$k$ 番目の位置を何度も聞く | `OccurrenceIndex` |
| 値の大小を含む問い合わせ（$lo\le a_i<hi$ の個数、区間で $k$ 番目に小さい値など）も必要 | [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html) |
| 途中で値の変更や挿入・削除がある | [DynamicWaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicWaveletMatrix.hpp.html) |
| 値の昇順の一覧と、値ごとの位置を `std::vector<std::vector<int>>` として受け取って自分で加工する | [Array](https://mkr33m.github.io/mkreem_library/Algorithm/Array.hpp.html) の `occurrence_positions` |
| 値を $0$ 始まりの順位に置き換えるだけ | [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) |
| 同じ値の連続を（値, 長さ）にまとめる | [RunLengthEncoding](https://mkr33m.github.io/mkreem_library/Algorithm/RunLengthEncoding.hpp.html) |

`OccurrenceIndex` が答えるのは「ちょうど `x` に等しい」要素だけで、異なる値の一覧や「`x` 以上で最小の値」は持ちません。問い合わせが数回なら、索引を作らず列を直接走査するほうが簡単です。

## 注意点

- 引数の順序は操作ごとに違います。`next(i, x)`、`prev(i, x)`、`count(l, r, x)`、`rank(r, x)` は位置が先、`kth(x, k)`、`kth(l, r, x, k)` は `x` のあとに `k` が来ます。`T` が `int` だと、取り違えてもコンパイルが通ります。
- `next` は `i` 以上、`prev` は `i` 以下なので、`i` より後ろ・前だけを探すときは、$0\le i<n$ のとき `next(i + 1, x)`、`prev(i - 1, x)` と書けます。`prev(-1, x)` は $-1$ を返します。
- $1$ 始まりの閉区間 $[L, R]$ は `count(L - 1, R, x)` です。$1$ 始まりの $K$ 番目は `kth(x, K - 1)` で、戻り値が $-1$ でなければ $1$ を足して出力します。
- 索引のコピーは独立していて、元を `build` し直してもコピーは変わりません。
- ハッシュから座標圧縮に切り替わっても、遅くなるだけで結果は変わりません。

## Verify

- [`tests/verify/occurrence_index/abc235_c.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/occurrence_index/abc235_c.test.cpp.html): [AtCoder ABC235 C](https://atcoder.jp/contests/abc235/tasks/abc235_c)。`std::vector<int>` から `const OccurrenceIndex idx(a);` を作り、問題の $1$ 始まりの $k$ 番目を `int i = idx.kth(x, k - 1);` で求め、`i == -1 ? -1 : i + 1` を出力します。
- [`tests/verify/occurrence_index/abc381_e.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/occurrence_index/abc381_e.test.cpp.html): [AtCoder ABC381 E](https://atcoder.jp/contests/abc381/tasks/abc381_e)。`std::string` から `OccurrenceIndex<char>` を作ります。累積和で決めた境界 `p` について、`idx.prev(p - 1, '/')` と `idx.next(p, '/')` で両側の最寄りの `/` を求めます。
- [`tests/verify/occurrence_index/static_range_frequency.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/occurrence_index/static_range_frequency.test.cpp.html): [Library Checker Static Range Frequency](https://judge.yosupo.jp/problem/static_range_frequency)。各クエリを `idx.count(l, r, x)` で答えます。
- [`tests/verify/contest_array/abc248_d.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/contest_array/abc248_d.test.cpp.html): [AtCoder ABC248 D](https://atcoder.jp/contests/abc248/tasks/abc248_d)。`Array.hpp` を include し、$1$ 始まりの閉区間のクエリを `idx.count(l - 1, r, x)` で答えます。

回帰テスト `tests/occurrence_index.cpp` は、`count`、`rank`、`next`、`prev`、`kth`、`contains` とビューの各操作を、位置を総当たりで集めた結果と照らし合わせます。端点は `INT_MIN` から `INT_MAX` まで、$k$ も範囲外の値を試します。列の型は `std::vector<int>`、`std::array`、`'\0'` を含む `std::string`、`std::vector<bool>`、`std::vector<std::string>`、`<` が一部のメンバーだけを比べる構造体、`long long` と `unsigned long long` の極値です。そのほか、ハッシュの同じスロットに集中する 128 種類の値（座標圧縮への切り替え）、頻出・中頻度の値が混ざる列、補助構造の閾値の前後の長さ、空の索引、`build` のやり直しとコピーも確かめます。
