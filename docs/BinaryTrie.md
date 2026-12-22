---
title: BinaryTrie
documentation_of: //DataStructure/BinaryTrie.hpp
---

## 概要

非負整数の多重集合を、子が 1 つだけの節点を省いて圧縮したバイナリトライ（2 進のトライ木）で持ちます。追加と削除のほか、全要素に XOR をかけた集合に対する次の問い合わせに答えます。

- ある値 `x` との XOR が最小（最大）になる要素を求める（`min_xor`、`argmin_xor`）。
- 小さい方から $k$ 番目の値、`x` 未満の個数、`x` の前後の値を求める（`kth_smallest`、`count_less`、`lower_bound`）。
- 含まれない最小の非負整数（mex）や、$k$ 番目の欠番を求める（`mex`、`kth_missing`）。
- 要素の組の XOR について、最小値と最大値、一定未満の組の数、最小全域木の重みを求める（`min_pair_xor`、`count_pairs_less`、`xor_mst_cost`）。

XOR のかけ方は 2 通りです。1 回の問い合わせだけなら各関数の `mask` 引数、以後のすべての問い合わせなら `xor_all` を使います。同じ値は個数で持つので、集合として使うなら `insert_unique`、多重集合として使うなら `insert` です。

`#include "DataStructure/BinaryTrie.hpp"` で使えます。C++17 以上で、`__builtin_clzll` と `__uint128_t` を使うため GCC / Clang を想定しています。

| テンプレート引数 | 内容 | 既定値 |
| --- | --- | --- |
| `T` | 要素の型。`bool` を除く 64 bit 以下の整数型 | `unsigned` |
| `Bits` | 値のビット数 $B$。1 以上 `std::numeric_limits<T>::digits` 以下で、値は 0 以上 $2^B$ 未満 | `std::numeric_limits<T>::digits` |
| `TrackMinPair` | `true` にすると `min_pair_xor` が $O(1)$ になる。分岐ごとに値を 1 つ余分に持ち、更新のたびに経路上で更新する | `false` |

`digits` は `int` が 31、`unsigned` が 32、`long long` が 63、`unsigned long long` が 64 です。`Bits` は値が収まる大きさにします（$10^9$ 以下なら `BinaryTrie<unsigned, 30>`）。`mex` と `kth_missing` が扱う範囲も `Bits` で決まります。

## 使用例

どれも `main` を含む独立したプログラムで、結果を直後に示します。ライブラリのルートを `-I` に指定してコンパイルします。

### 追加・削除、XOR、順位、前後の検索

```cpp
#include <iostream>
#include "DataStructure/BinaryTrie.hpp"

int main() {
    BinaryTrie<int, 4> t;  // 値は 0 以上 16 未満
    std::cout << t.insert(5) << ' ' << t.insert(5) << ' ' << t.insert_unique(5) << '\n';
    t.insert(3);
    t.insert(12);  // 多重集合 {3, 5, 5, 12}
    std::cout << t.size() << ' ' << t.distinct_size() << ' ' << t.count(5) << '\n';
    std::cout << t.min_xor(6) << ' ' << t.argmin_xor(6) << ' ' << t.max_xor(6) << '\n';
    std::cout << t.count_less(5) << ' ' << t.count_range(4, 13) << ' ' << t.kth_smallest(2) << '\n';
    std::cout << t.lower_bound(6).value_or(-1) << ' ' << t.floor(6).value_or(-1) << ' '
              << t.upper_bound(12).value_or(-1) << '\n';
    t.xor_all(6);  // 全要素を 6 と XOR して {3, 3, 5, 10}
    std::cout << t.count(3) << ' ' << t.kth_smallest(0) << ' ' << t.pop_max() << '\n';
    std::cout << t.erase(3, 5) << ' ' << t.size() << '\n';
}
```

結果です。1 行目の `insert` は追加後の個数（1、2）を返し、`insert_unique(5)` は 5 がすでにあるので `false`（0）を返します。3 行目は、`min_xor(6)` が `5 ^ 6 = 3`、`argmin_xor(6)` がその相手の 5、`max_xor(6)` が `12 ^ 6 = 10` です。4 行目の `count_range(4, 13)` は、4 以上 13 未満の 5、5、12 の 3 個です。5 行目の `upper_bound(12)` は、12 より大きい値がないので `nullopt` で、`value_or(-1)` が -1 にします。`xor_all(6)` のあと集合は `{3, 3, 5, 10}` なので、6 行目は 3 が 2 個、最小が 3 で、`pop_max()` は最大の 10 を取り除いて返します。7 行目の `erase(3, 5)` は、3 が 2 個しかないので 2 個を削除して 2 を返します。

```text
1 2 0
4 3 2
3 5 10
1 3 5
12 5 -1
2 3 10
2 1
```

### mask、列挙、欠番

```cpp
#include <cstddef>
#include <iostream>
#include <vector>
#include "DataStructure/BinaryTrie.hpp"

void show(const std::vector<int>& a) {
    for (std::size_t i = 0; i < a.size(); ++i) std::cout << a[i] << (i + 1 < a.size() ? ' ' : '\n');
}

int main() {
    BinaryTrie<int, 3> t;  // 値は 0 以上 8 未満
    t.build({0, 1, 2, 4, 5});
    show(t.to_vector());   // 昇順の全要素
    show(t.to_vector(7));  // 各要素を 7 と XOR した値の昇順
    std::cout << t.count_less(4, 7) << ' ' << t.kth_smallest(2, 7) << ' '
              << t.lower_bound(4, 7).value_or(-1) << ' ' << t.floor(4, 7).value_or(-1) << '\n';
    std::cout << t.mex() << ' ' << t.kth_missing(1).value_or(-1) << ' ' << t.kth_missing(3).value_or(-1) << '\n';
    std::cout << t.mex(7) << ' ' << t.kth_missing(2, 7).value_or(-1) << '\n';
    t.build({0, 1, 2, 3, 4, 5, 6, 7});
    std::cout << t.mex() << ' ' << t.kth_missing(0).has_value() << '\n';
}
```

結果です。`mask` を渡した関数は、各要素を `mask` と XOR した集合で答えます。3 行目は、XOR 後の `{2, 3, 5, 6, 7}` について、4 未満が 2 個、昇順で 0 始まりの 2 番目が 5、4 以上で最小が 5、4 以下で最大が 3 です。4 行目の `mex()` は `{0, 1, 2, 4, 5}` にない最小の 3 です。欠番は 3、6、7 なので、`kth_missing(1)` は 6、`kth_missing(3)` は `nullopt` です。5 行目は XOR 後の集合に対する答えで、mex は 0、欠番 0、1、4 のうち 0 始まりの 2 番目は 4 です。0 以上 8 未満がすべて含まれると、`mex()` は $2^B = 8$ になり、欠番はなくなります。

```text
0 1 2 4 5
2 3 5 6 7
2 5 5 3
3 6 -1
0 4
8 0
```

### 最小のペアと最小全域木

```cpp
#include <iostream>
#include "DataStructure/BinaryTrie.hpp"

int main() {
    BinaryTrie<int, 4, true> t;  // TrackMinPair = true
    t.build({1, 2, 3, 8});
    std::cout << t.min_pair_xor() << ' ' << t.max_pair_xor() << '\n';
    std::cout << t.count_pairs_less(3) << ' ' << t.count_pairs_range(2, 10) << '\n';
    std::cout << t.xor_mst_cost() << '\n';
    t.erase(3);   // {1, 2, 8}
    std::cout << t.min_pair_xor() << '\n';
    t.insert(8);  // {1, 2, 8, 8}
    std::cout << t.min_pair_xor() << '\n';
}
```

結果です。`{1, 2, 3, 8}` の 2 要素の XOR は 3、2、9、1、10、11 で、最小は 1（2 と 3）、最大は 11（3 と 8）です。3 未満の組は (1, 3) と (2, 3) の 2 組、2 以上 10 未満の組は (1, 2)、(1, 3)、(1, 8) の 3 組です。最小全域木は辺 (2, 3)、(1, 3)、(1, 8) で、重みは 1、2、9 なので和は 12 です。3 を削除すると最小は 1 と 2 の XOR の 3 になり、8 を重複させると 0 になります。

```text
1 11
2 3
12
3
0
```

## API 早見表

`a` は集合の要素、`v` は `std::vector<T>`、`x`、`l`、`r` はしきい値や探す値、`k` は 0 始まりの順位、`c` は個数です。`mask` は省略すると 0 で、`mask` を取る関数は、各要素 `a` を `a ^ mask` に置き換えた集合を対象にします。判定にも返り値にも `a ^ mask` の値を使います（`argmin_xor`、`argmax_xor` だけは、XOR をかける前の要素 `a` を返します）。

### 構築と状態

| 操作 | 内容 |
| --- | --- |
| `BinaryTrie<T, Bits, TrackMinPair> t;` | 空の集合を作る。 |
| `BinaryTrie<T, Bits, TrackMinPair> t(v);`、`t.build(v)` | `v`（順不同、重複可）から作り直す。以前の要素と `xor_all` の累積は捨てる。 |
| `t.build_sorted(v)` | 昇順（重複可）の `v` から作り直す。昇順でないと `assert` に失敗する。 |
| `t.reserve(m)` | 異なる値 `m` 種類ぶんの領域を確保する。 |
| `t.clear()` | 空にして、`xor_all` の累積も 0 に戻す。確保した容量は残る。 |
| `t.size()`、`t.empty()`、`t.distinct_size()` | 要素数（重複を数える、`int`）、空か、異なる値の個数。 |
| `t.memory_bytes()` | 確保済みの容量のバイト数。使用中の分ではない。 |

### 追加と削除

| 操作 | 内容 |
| --- | --- |
| `t.insert(x, c = 1)` | `x` を `c` 個追加し、追加後の `x` の個数を返す。`c > 0`。 |
| `t.insert_unique(x)` | `x` がなければ 1 個追加して `true`、あれば何もせず `false` を返す。 |
| `t.erase(x, c = 1)` | `x` を最大 `c` 個削除し、実際に削除した個数を返す。`x` がなければ 0。`c > 0`。 |
| `t.erase_all(x)` | `x` をすべて削除し、削除した個数を返す。 |
| `t.xor_all(m)` | 今ある全要素を `m` と XOR する。呼ぶたびに累積する。この後に追加する値は XOR されない。 |
| `t.pop_kth(k, mask = 0)` | `a ^ mask` が昇順で 0 始まり `k` 番目の要素を 1 個削除し、その `a ^ mask` を返す。取り除いた要素 `a` が欲しいときは、返り値にもう一度 `mask` を XOR する。 |
| `t.pop_min(mask = 0)`、`t.pop_max(mask = 0)` | `a ^ mask` が最小、最大の要素を 1 個削除し、その `a ^ mask` を返す。 |

### 個数と存在

| 操作 | 内容 |
| --- | --- |
| `t.count(x)`、`t.contains(x)` | `x` の個数、1 個以上あるか。範囲外の `x` は 0、`false`。`mask` はなく、`x` は今の集合（`xor_all` の後）の値で指す。`a ^ mask == x` の個数は `count(x ^ mask)`。 |

### XOR が最小・最大の要素

| 操作 | 内容 |
| --- | --- |
| `t.min_xor(x)`、`t.max_xor(x)` | `a ^ x` の最小値、最大値を返す。空でないこと。 |
| `t.argmin_xor(x)`、`t.argmax_xor(x)` | `a ^ x` が最小、最大になる要素 `a` を返す（XOR をかける前の相手）。空でないこと。 |
| `t.min(mask = 0)`、`t.max(mask = 0)` | `a ^ mask` の最小値、最大値を返す。`min_xor(mask)`、`max_xor(mask)` と同じ関数。空でないこと。 |

### 順位と k 番目

| 操作 | 内容 |
| --- | --- |
| `t.count_less(x, mask = 0)`、`t.count_less_equal(x, mask = 0)` | `a ^ mask` が `x` 未満、`x` 以下の要素の数（重複を数える）。 |
| `t.count_greater(x, mask = 0)`、`t.count_greater_equal(x, mask = 0)` | `a ^ mask` が `x` より大きい、`x` 以上の要素の数。 |
| `t.count_range(l, r, mask = 0)` | `l <= a ^ mask < r` の要素の数。`l >= r` なら 0。 |
| `t.distinct_less(x, mask = 0)` | `a ^ mask < x` となる異なる値の個数。 |
| `t.kth_smallest(k, mask = 0)`、`t.kth_largest(k, mask = 0)` | `a ^ mask` を昇順、降順に並べたときの 0 始まり `k` 番目の値（同じ値は個数ぶん数える）。`0 <= k < size()`。 |
| `t.kth_distinct(k, mask = 0)` | 異なる `a ^ mask` を昇順に並べたときの 0 始まり `k` 番目の値。`0 <= k < distinct_size()`。 |

### 前後の検索

`std::optional<T>` を返し、該当する値がなければ（空の集合でも）`std::nullopt` です。

| 操作 | 内容 |
| --- | --- |
| `t.lower_bound(x, mask = 0)` | `a ^ mask >= x` を満たす最小の `a ^ mask`。 |
| `t.upper_bound(x, mask = 0)` | `a ^ mask > x` を満たす最小の `a ^ mask`。 |
| `t.floor(x, mask = 0)` | `a ^ mask <= x` を満たす最大の `a ^ mask`。 |
| `t.prev(x, mask = 0)` | `a ^ mask < x` を満たす最大の `a ^ mask`。 |

### 欠番（mex）

| 操作 | 内容 |
| --- | --- |
| `t.mex(mask = 0)` | `a ^ mask` に含まれない最小の非負整数（`std::uint64_t`）。0 以上 $2^B$ 未満がすべて含まれるときは $2^B$。 |
| `t.kth_missing(k, mask = 0)` | `a ^ mask` に含まれない 0 以上 $2^B$ 未満の整数を小さい順に並べたときの 0 始まり `k` 番目（`std::optional<T>`）。`k` は `std::uint64_t`。欠番が `k + 1` 個に満たなければ `std::nullopt`。`kth_missing(0)` が `mex()` と同じ値になるのは範囲内に欠番があるときだけで、全域が埋まっていると前者は `std::nullopt`、後者は $2^B$。 |

### 列挙

| 操作 | 内容 |
| --- | --- |
| `t.for_each(f, mask = 0)` | 異なる `a ^ mask` を昇順に、`f(値, 個数)` の形で呼ぶ。`f` は `(T, int)` を受け取る。 |
| `t.items(mask = 0)` | `(値, 個数)` の `std::vector<std::pair<T, int>>` を昇順に返す。 |
| `t.to_vector(mask = 0)` | 同じ値を個数ぶん含む `a ^ mask` の `std::vector<T>` を昇順に返す。 |

### 要素の組と最小全域木

組は添字の異なる 2 要素で、同じ値が複数あれば別の要素として数えます。2 要素の XOR は `xor_all` で変わらないので、これらの関数に `mask` はなく、`xor_all` の影響も受けません。

| 操作 | 内容 |
| --- | --- |
| `t.min_pair_xor()`、`t.max_pair_xor()` | 組の XOR の最小値、最大値を返す。`size() >= 2`。同じ値が 2 個以上あれば最小は 0。 |
| `t.count_pairs_less(x)` | XOR が `x` 未満の組の数を返す（`long long`）。`x` が 0 以下なら 0、$2^B$ 以上なら全部の組。 |
| `t.count_pairs_range(l, r)` | XOR が `l` 以上 `r` 未満の組の数を返す（`long long`）。`l >= r` なら 0。 |
| `t.xor_mst_cost()` | 各要素を頂点、2 要素の XOR を辺の重みとする完全グラフの最小全域木の、重みの和を返す。同じ値は重み 0 で結ばれる。空や 1 個なら 0。 |

## 前提と境界

- **値の範囲**: キー、`mask`、`xor_all` の引数、`min_xor` や `argmin_xor` などの `x` は `T` 型で、`T` が符号付きでも 0 以上 $2^B$ 未満を前提にします。違反は `assert` で検出しますが（`NDEBUG` では検査されません）、すべてを検出できるとは限りません。検査するのは `T` に変換した後の値なので、`T` より広い型の値を渡して上位の桁が落ち、範囲内の別の値になったときは検出されません。`kth_missing` と `mex` は、欠番が足りずに `std::nullopt`（`mex` では $2^B$）になるときや集合が空のとき、`for_each`、`items`、`to_vector` は集合が空のときに、`mask` を調べる前に返ります。`erase`、`erase_all` のキーは `assert` で検査せず、`T` に変換した後の値が $2^B$ 以上のとき（`T` が符号付きなら負のときも）、何もせず 0 を返します。桁が落ちて範囲内になった値は、そのまま削除の対象です。
- **しきい値は範囲外でもよい**: `count`、`contains`、`count_less` などの個数を数える関数、前後の検索、`count_pairs_less`、`count_pairs_range` の `x`、`l`、`r` には、任意の整数型の値を渡せます。負の値や $2^B$ 以上の値でもかまいません。型を `T` に変換する前に比べるので、`BinaryTrie<unsigned>` に `-1` を渡しても `UINT_MAX` ではなく「どの値より小さい」として扱います。空でない集合では、`count_less(-1)` は 0、`lower_bound(-1)` は最小値、`floor(-1)` は `nullopt` です。
- **添字と区間**: `k` は 0 始まりです。`count_range` と `count_pairs_range` の区間 `[l, r)` は半開区間で、`l >= r` なら 0 です。
- **個数の上限**: `size()` は `int` なので、合計が `INT_MAX` を超える `insert` は `std::length_error` を投げ、集合は変わりません。`INT_MAX` を超える長さの配列を `build_sorted` に渡したときや、`INT_MAX` を超える値を `reserve` に渡したときも同じです。
- **戻り値の型**: 個数を返す関数と `size()` は `int`、`count_pairs_less` と `count_pairs_range` は `long long`、`mex` は `std::uint64_t` です。`xor_mst_cost` は、`Bits` が 32 以下なら `std::uint64_t`、それ以外は `__uint128_t` を返します。型名は公開されていないので `auto` で受けます。`__uint128_t` は `std::cout` に直接渡せません。重みの和は $2^{127}$ 未満なので、`__int128_t` に変換すれば [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) の `operator<<` で出力できます。
- **列挙中の変更**: `for_each` に渡す関数の中で、その集合を変更しないでください。

### 空の集合と k の前提

次の関数は前提を `assert` で検査します（`NDEBUG` では検査されず、結果は保証されません）。

| 関数 | 前提 |
| --- | --- |
| `min`、`max`、`min_xor`、`max_xor`、`argmin_xor`、`argmax_xor`、`pop_min`、`pop_max` | 空でない |
| `kth_smallest`、`kth_largest`、`pop_kth` | `0 <= k < size()` |
| `kth_distinct` | `0 <= k < distinct_size()` |
| `min_pair_xor`、`max_pair_xor` | `size() >= 2` |

これ以外は空でも使えます。個数を数える関数は 0、前後の検索は `nullopt`、`xor_mst_cost` は 0 を返し、`for_each` は何も呼ばず、`items` と `to_vector` は空の `std::vector` を返します。空の集合では、`kth_missing(k)` は `k`（$k \ge 2^B$ なら `nullopt`）、`mex()` は 0 です。

## 計算量とメモリ

$n$ は要素数（重複を数える）、$d$ は異なる値の個数、$B$ は `Bits` です。

| 操作 | 時間 |
| --- | --- |
| `build_sorted` | $O(n)$ |
| `build`、コンストラクタ | $O(n \log (n+1))$（整列が支配的） |
| `insert`、`insert_unique` | 償却 $O(B)$ |
| `erase`、`erase_all`、`pop_kth`、`pop_min`、`pop_max` | $O(B)$ |
| `xor_all` | $O(1)$ |
| 早見表の「個数と存在」「XOR が最小・最大の要素」「順位と k 番目」「前後の検索」「欠番（mex）」の各関数 | $O(B)$ |
| `for_each`、`items` | $O(d)$（`for_each` は `f` の時間を除く） |
| `to_vector` | $O(n)$ |
| `min_pair_xor` | `TrackMinPair = true` なら $O(1)$、既定は $O(d)$ |
| `max_pair_xor`、`count_pairs_less`、`count_pairs_range` | $O(dB)$ 以内 |
| `xor_mst_cost` | $O(dB \log (d+1))$ 以内 |

- `insert` の償却は、葉と分岐の配列の再確保によるものです。同時に存在する異なる値の最大数が分かるなら、`reserve` しておくと再確保は起きません。
- `xor_all` の累積と `mask` を合わせた XOR が 0 のとき、`count_less` や `count_range` など重複を数える順位の関数は、各分岐で `pivot` との大小比較だけで降ります。`kth_smallest` と `kth_largest` は、左の子の要素数との比較だけで降ります。どちらもビットを調べずに済むので、定数倍が小さくなります。計算量は変わりません。
- `min_pair_xor` は、同じ値が 2 個以上あれば `TrackMinPair` に関係なく $O(1)$ で 0 を返します。
- `max_pair_xor`、`count_pairs_less`、`count_pairs_range`、`xor_mst_cost` は、$d$ に比例する時間がかかりうるので、更新のたびに呼ぶ使い方には向きません。

**メモリ**: 葉（キーと個数）と分岐を別々の配列に持ち、異なる値が $d$ 個（$d \ge 1$）なら、葉が $d$ 個、分岐が $d-1$ 個です。空なら葉も分岐も 0 個です。節点の数は $B$ によらず $O(d)$ です。削除した節点は次の追加で再利用するので、確保される容量は、同時に存在した異なる値の個数の最大値と `reserve` で決まります。削除しても縮まず、`clear()` でも解放しません。`TrackMinPair = true` では、分岐ごとに `T` と同じ幅の整数が 1 個増えます。確保済みの容量は `memory_bytes()` で分かります。

## 使い分け

| 状況 | 使うもの |
| --- | --- |
| 集合（重複なし）として、存在判定、前後の検索、XOR 最小 | `insert_unique`、`erase`、`contains`、`lower_bound`、`floor`、`min_xor` |
| 多重集合として個数を扱う | `insert(x, c)`、`erase(x, c)`、`count(x)`。`c` が大きくても時間は変わらない |
| 要素が最初から多い | 昇順に並んでいれば `build_sorted`（$O(n)$）、そうでなければ `build`（$O(n \log (n+1))$） |
| あとから追加する分の容量も先に確保したい | `reserve(m)` のあとに `build_sorted` |
| 全要素への XOR が以後ずっと続く | `xor_all` |
| その問い合わせだけ XOR をかけたい | `mask` 引数 |
| 更新のたびに `min_pair_xor` が要る | `TrackMinPair = true` |
| `min_pair_xor` を数回しか呼ばない | 既定の `false` |
| 過去の版、2 つの版の差（配列の区間）、木のパス上の集合 | [PersistentBinaryTrie](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentBinaryTrie.hpp.html)（`pop`、欠番、列挙、ペアの関数は BinaryTrie にだけある） |
| XOR が不要で、値がいくつかの連続した区間にまとまる（重複なし） | [RangeSet](https://mkr33m.github.io/mkreem_library/DataStructure/RangeSet.hpp.html)。計算量は値の個数ではなく区間の数で決まる |

`xor_all(m)` は今ある要素を書き換えた扱いになり、以後の `count`、`erase`、`min_xor` などは XOR 後の値で動きます。あとから `insert(x)` した `x` はそのまま入り、XOR されません。`mask` 引数は、その 1 回の問い合わせだけを XOR 後の集合に対して行い、XOR 自体は集合に反映されません。`pop_kth`、`pop_min`、`pop_max` は `mask` 付きでも、`a ^ mask` の順で選んだ要素を 1 個削除するだけで、返り値が `a ^ mask` になります。

## 仕組み

- **木の形**: 葉は異なる値ごとに 1 個で、キーと個数を持ちます。分岐は必ず子を 2 個持ち、共通の接頭辞と分かれるビットを表す値（`pivot`）、左右の要素数、部分木の異なる値の個数を持ちます。分かれるビットの位置は根から葉へ向かって必ず下がるので、根から葉までの分岐は高々 $B$ 個です。順位や k 番目は、この個数を足し引きして求めます。
- **XOR のかけ方**: `mask` の $j$ ビット目が 1 のとき、$j$ ビット目で分かれる分岐では、左右の子の大小が入れ替わります。降りる向きと小さい側を入れ替えるだけで、木を作り直さずに、XOR 後の最小・順位・k 番目・前後・欠番が求まります。`xor_all` は全体にかかる XOR の値を 1 つ持つだけで、`insert` や `count` は、その値を `x` にかけてから木を引きます。
- **最小のペアと最大のペア**: `TrackMinPair = true` では、各分岐が部分木の中の最小の XOR を持ちます。左右の子が 1 要素ずつならその 2 つの XOR、そうでなければ子の値の小さい方です。子の中に組があれば、左右をまたぐ組より必ず小さいからです。$d \ge 2$ のとき、最大のペアは根の分岐の左右をまたぐ組の中にあります。異なる値が少ない側の各値について、反対側との XOR の最大を求めて探します。$d = 1$（全要素が同じ値）なら根が葉なので、最大は 0 です。
- **最小全域木**: 分岐ごとに、左右をつなぐ XOR 最小の辺を 1 本足します。異なる値が少ない側の各値について、反対側での XOR 最小を $O(B)$ で求めます。少ない側を走査するので、各値が走査されるのは $O(\log d)$ 回で、全体は $O(dB \log (d+1))$ です。
- **欠番**: `kth_missing` は、各分岐で「分岐点より小さい側にある欠番の数」（分岐点の値から、その側の異なる値の個数を引いた数）と `k` を比べて、降りる側を決めます。大きい側へ降りるときは、飛ばした側の異なる値の個数を `k` に足します。

## Verify

- [Library Checker Set Xor-Min](https://judge.yosupo.jp/problem/set_xor_min): `BinaryTrie<unsigned, 30>` を `insert_unique`、`erase` で更新し、`min_xor` で答えます（`tests/verify/binary_trie/set_xor_min.test.cpp`）。
- [Library Checker Predecessor Problem](https://judge.yosupo.jp/problem/predecessor_problem): `BinaryTrie<int, 24>` に初期集合を `build_sorted` で入れ、`insert_unique`、`erase`、`contains`、`lower_bound`、`floor` で答えます（`tests/verify/binary_trie/predecessor_problem.test.cpp`）。
- [AtCoder ABC308 G](https://atcoder.jp/contests/abc308/tasks/abc308_g): 重複を許す追加と削除の途中で、`BinaryTrie<unsigned, 30, true>` の `min_pair_xor` を答えます（`tests/verify/binary_trie/abc308_g.test.cpp`）。

AtCoder の問題は公開サンプルでの検証で、提出が AC になることを確認したものではありません。`tests/binary_trie.cpp` は、`BinaryTrie<int, 5, true>`、`BinaryTrie<uint8_t, 8>`、`BinaryTrie<uint64_t, 64, true>` で乱数の操作列を配列による愚直な計算と比べ、最小全域木は Prim 法とも比べます。全域が使われた集合の mex、深さ 64 の木、個数が `INT_MAX` に達する場合も確認します。`benchmarks/binary_trie.cpp` は、1 bit ずつ降りる非圧縮のトライと、時間と確保した容量を比べる計測用のプログラムです。
