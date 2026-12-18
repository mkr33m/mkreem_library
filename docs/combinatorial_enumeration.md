---
title: combinatorial_enumeration
documentation_of: //Algorithm/combinatorial_enumeration.hpp
---

## 概要

組合せ、ペアリング、重複組合せ、部分順列、直積、整数分割、合成、集合分割を列挙します。組合せとペアリングは、次・前の列への更新、辞書順の順位、順位からの復元にも対応します。`Algorithm/next_combination.hpp` と `Algorithm/next_pairing.hpp` は、このヘッダを読み込むだけの互換ヘッダです。

## 目的別の使い分け

| 目的 | 使う API |
| --- | --- |
| $n$ 個から $k$ 個を辞書順に列挙する | `for_each_combination(n, k, f)` |
| $k$ がコンパイル時に決まる | `for_each_combination<K>(n, f)`。`std::array` を渡す |
| $n\le64$ で集合を整数で扱う | `for_each_combination_mask(n, k, f)`。整数の昇順 |
| 隣り合う選び方の差分で値を更新する | `for_each_combination_gray(n, k, f)` |
| 配列を自分で進める | `next_combination`、`prev_combination` |
| $2M$ 人を $M$ 組に分ける | `for_each_pairing(n, f)` |
| ペアの追加と取り消しで値を持ち回る | `for_each_pairing(n, add, undo, f)` |
| 一部の人だけをペアにする | `for_each_partial_pairing(n, pairs, f)` または `for_each_partial_pairing(n, f)` |
| ペアリングを配列で進める | `next_pairing`、`prev_pairing` |
| 個数、順位、順位からの復元 | `count_combinations`、`combination_rank`、`combination_unrank`、`count_pairings`、`pairing_rank`、`pairing_unrank` |
| 重複を許して選ぶ、順序付きで選ぶ | `for_each_combination_with_repetition`、`for_each_partial_permutation` |
| 各座標の範囲が違う直積 | `for_each_cartesian_product(sizes, f)` |
| 整数分割、合成、集合分割 | `for_each_integer_partition`、`for_each_composition`、`for_each_weak_composition`、`for_each_set_partition` |

## 使用例

### 組合せ

```cpp
#include <array>
#include <iostream>
#include <vector>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    for_each_combination(4, 2, [](const std::vector<int>& a) {
        std::cout << a[0] << ' ' << a[1] << '\n';
    });
    // 0 1
    // 0 2
    // 0 3
    // 1 2
    // 1 3
    // 2 3

    for_each_combination<3>(4, [](const std::array<int, 3>& a) {
        std::cout << a[0] << a[1] << a[2] << '\n';
    });
    // 012
    // 013
    // 023
    // 123

    // 訪問関数が bool を返すと、false で停止する。停止すると全体も false を返す。
    bool finished = for_each_combination(5, 2, [](const auto& a) { return a[0] < 1; });
    std::cout << finished << '\n';
    // 0

    // next / prev は有効な配列を渡す。端では配列を変えずに false。
    std::vector<int> idx{2, 3};
    bool moved = next_combination(idx, 4);
    std::cout << moved << ' ' << idx[0] << ' ' << idx[1] << '\n';
    // 0 2 3
}
```

### ビットマスク

```cpp
#include <iostream>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    for_each_combination_mask(4, 2, [](unsigned long long mask) {
        std::cout << mask << '\n';
    });
    // 3
    // 5
    // 6
    // 9
    // 10
    // 12

    // n = 64 でも使える。64 ビット中の 63 個を選ぶ方法は 64 通り。
    auto x = first_combination_mask(64, 63);
    int count = 1;
    while (next_combination_mask(x, 64)) ++count;
    std::cout << count << '\n';
    // 64

    // n = 0 は空集合の 1 通り。
    for_each_combination_mask(0, 0, [](unsigned long long mask) {
        std::cout << mask << '\n';
    });
    // 0
}
```

### 差分で進める Gray code

`(配列, out, in)` の `out` が取り除いた値、`in` が加えた値です。最初の 1 回だけ `-1, -1` です。選んだ値の和を差分で更新する例です。

```cpp
#include <iostream>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    long long sum = 0;
    for_each_combination_gray(4, 2, [&](const auto& a, int out, int in) {
        if (out < 0) {
            sum = a[0] + a[1];
        } else {
            sum += in - out;
        }
        std::cout << a[0] << ' ' << a[1] << ' ' << out << ' ' << in << ' ' << sum << '\n';
    });
    // 0 1 -1 -1 1
    // 1 2 0 2 3
    // 0 2 1 0 2
    // 2 3 0 3 5
    // 1 3 2 1 4
    // 0 3 1 0 3
}
```

### ペアリング

`add(x, y)` はペアを決めた直後、`undo(x, y)` は探索を戻すときに呼ばれます。訪問関数の引数は、`a[2*i]` と `a[2*i+1]` が同じペアの長さ $n$ の列です。早期終了しても、追加済みのペアすべてに `undo` が呼ばれて元の状態に戻ります。

```cpp
#include <iostream>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    long long sum = 0;
    auto add = [&](int x, int y) { sum += x * y; };
    auto undo = [&](int x, int y) { sum -= x * y; };
    for_each_pairing(4, add, undo, [&](const auto& a) {
        std::cout << a[0] << a[1] << ' ' << a[2] << a[3] << ' ' << sum << '\n';
    });
    // 01 23 6
    // 02 13 3
    // 03 12 2

    bool finished = for_each_pairing(4, add, undo, [&](const auto&) { return false; });
    std::cout << finished << ' ' << sum << '\n';
    // 0 0
}
```

部分ペアリングは、$n$ 人から `pairs` 組を選びます。余った人は列に含まれません。`pairs` を省くと、0 組から $\lfloor n/2\rfloor$ 組までのすべてです。

```cpp
#include <iostream>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    int exact = 0, all = 0;
    for_each_partial_pairing(4, 1, [&](const auto&) { ++exact; });
    for_each_partial_pairing(4, [&](const auto&) { ++all; });
    std::cout << exact << ' ' << all << '\n';
    // 6 10
}
```

### next_pairing と順位

```cpp
#include <array>
#include <iostream>
#include <vector>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    std::array<int, 4> p = first_pairing<4>();
    int count = 0;
    do {
        ++count;
    } while (next_pairing(p));
    std::cout << count << ' ' << p[0] << p[1] << ' ' << p[2] << p[3] << '\n';
    // 3 03 12

    std::vector<int> a{0, 3, 1, 2};
    std::cout << count_pairings(4) << ' ' << pairing_rank(a) << '\n';
    // 3 2
    auto b = pairing_unrank(4, 1);
    std::cout << b[0] << b[1] << ' ' << b[2] << b[3] << '\n';
    // 02 13
}
```

### 個数、順位、復元

順位は辞書順で 0 始まりです。

```cpp
#include <iostream>
#include <stdexcept>
#include <vector>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    std::cout << count_combinations(4, 2) << '\n';
    // 6
    std::cout << combination_rank(std::vector<int>{1, 3}, 4) << '\n';
    // 4
    auto a = combination_unrank(4, 2, 4);
    std::cout << a[0] << ' ' << a[1] << '\n';
    // 1 3

    // 既定の long long に収まらない値は std::overflow_error。
    try {
        count_combinations(67, 33);
    } catch (const std::overflow_error&) {
        std::cout << "overflow\n";
    }
    // overflow

    // Int を明示すると 128 ビットまで扱える。
    auto big = count_combinations<unsigned __int128>(100, 50);
    std::cout << (unsigned long long)(big / 1000000000000000000ULL) << '\n';
    // 100891344545
}
```

### その他の列挙

```cpp
#include <iostream>
#include <vector>
#include "Algorithm/combinatorial_enumeration.hpp"

void show(const std::vector<int>& a) {
    std::cout << '[';
    for (std::size_t i = 0; i < a.size(); ++i) std::cout << (i ? " " : "") << a[i];
    std::cout << "]\n";
}

int main() {
    for_each_combination_with_repetition(3, 2, show);
    // [0 0]
    // [0 1]
    // [0 2]
    // [1 1]
    // [1 2]
    // [2 2]

    for_each_partial_permutation(3, 2, show);
    // [0 1]
    // [0 2]
    // [1 0]
    // [1 2]
    // [2 0]
    // [2 1]

    for_each_cartesian_product({2, 3}, show);
    // [0 0]
    // [0 1]
    // [0 2]
    // [1 0]
    // [1 1]
    // [1 2]

    for_each_integer_partition(4, show);
    // [4]
    // [3 1]
    // [2 2]
    // [2 1 1]
    // [1 1 1 1]

    for_each_composition(3, show);
    // [1 1 1]
    // [1 2]
    // [2 1]
    // [3]

    for_each_composition(4, 2, show);
    // [1 3]
    // [2 2]
    // [3 1]

    for_each_weak_composition(2, 2, show);
    // [0 2]
    // [1 1]
    // [2 0]

    for_each_set_partition(3, show);
    // [0 0 0]
    // [0 0 1]
    // [0 1 0]
    // [0 1 1]
    // [0 1 2]
}
```

## 全公開 API

`n`、`k` は `int`、`K`、`N` は `std::size_t` のテンプレート引数です。`a` は `std::vector` や `std::array` などの列、`Int` は整数型です。

### 組合せ

| API | 内容 | 戻り値 |
| --- | --- | --- |
| `first_combination(n, k)`、`last_combination(n, k)` | 辞書順の最初と最後 | `std::vector<int>` |
| `first_combination<K>(n)`、`last_combination<K>(n)` | 固定長版 | `std::array<int, K>` |
| `is_valid_combination(a, n)` | $0\le a_0<\cdots<a_{k-1}<n$ か | `bool` |
| `next_combination(a, n)`、`prev_combination(a, n)` | `std::vector<int>` または `std::array<int, K>` を進める、戻す | `bool` |
| `for_each_combination(n, k, f)` | 辞書順に訪問する。`f(const std::vector<int>&)` | `bool` |
| `for_each_combination<K>(n, f)` | 固定長版。`f(const std::array<int, K>&)` | `bool` |
| `first_combination_mask(n, k)`、`last_combination_mask(n, k)` | 整数順の最初と最後 | `std::uint64_t` |
| `next_combination_mask(mask, n)`、`prev_combination_mask(mask, n)` | 符号なし整数型のマスクを進める、戻す | `bool` |
| `for_each_combination_mask(n, k, f)` | 整数の昇順に訪問する。`f(std::uint64_t)` | `bool` |
| `for_each_combination_gray(n, k, f)` | `f(const std::vector<int>&, int out, int in)` | `bool` |

### ペアリング

| API | 内容 | 戻り値 |
| --- | --- | --- |
| `first_pairing(n)`、`last_pairing(n)` | 辞書順の最初と最後。$n$ は偶数 | `std::vector<int>` |
| `first_pairing<N>()`、`last_pairing<N>()` | 固定長版。$N$ は偶数 | `std::array<int, N>` |
| `is_valid_pairing(a)` | 有効なペアリングの列か | `bool` |
| `next_pairing(a)`、`prev_pairing(a)` | `std::vector<T>` または `std::array<T, N>` を進める、戻す | `bool` |
| `for_each_pairing(n, f)` | すべてのペアリングを辞書順に訪問 | `bool` |
| `for_each_pairing(n, add, undo, f)` | 探索でペアを決める、戻すたびに `add(x, y)`、`undo(x, y)` | `bool` |
| `for_each_partial_pairing(n, pairs, f)` | `pairs` 組だけを選ぶ | `bool` |
| `for_each_partial_pairing(n, f)` | 0 組から $\lfloor n/2\rfloor$ 組まですべて | `bool` |

### 個数と順位

| API | 内容 | 戻り値 |
| --- | --- | --- |
| `count_combinations<Int>(n, k)` | $\binom{n}{k}$。範囲外の選び方は 0 | `Int`。既定は `long long` |
| `combination_rank<Int>(a, n)` | 辞書順の順位。0 始まり | `Int`。既定は `long long` |
| `combination_unrank(n, k, rank)` | 順位から組合せを復元する。型は `rank` から決まる | `std::vector<int>` |
| `count_pairings<Int>(n)` | $(n-1)!!$。奇数または負なら 0 | `Int`。既定は `long long` |
| `pairing_rank<Int>(a)` | 辞書順の順位。0 始まり | `Int`。既定は `long long` |
| `pairing_unrank(n, rank)` | 順位からペアリングを復元する。型は `rank` から決まる | `std::vector<int>` |

### その他の列挙

訪問関数には毎回 `const std::vector<int>&` を渡します。

| API | 渡す列 |
| --- | --- |
| `for_each_combination_with_repetition(n, k, f)` | $[0,n)$ の長さ $k$ の広義昇順列。辞書順 |
| `for_each_partial_permutation(n, k, f)` | $[0,n)$ から重複なく選んだ長さ $k$ の列。辞書順 |
| `for_each_cartesian_product(sizes, f)` | $0\le a_i<\mathrm{sizes}_i$ の列。末尾の添字が最も速く動く。`sizes` は `const std::vector<int>&` |
| `for_each_integer_partition(n, f)` | 広義降順の正整数列で和が $n$。分割同士は辞書順の逆 |
| `for_each_composition(n, k, f)` | 和が $n$ の正整数 $k$ 個。辞書順 |
| `for_each_composition(n, f)` | 和が $n$ の正整数列。項数は自由。辞書順 |
| `for_each_weak_composition(n, k, f)` | 和が $n$ の非負整数 $k$ 個。辞書順 |
| `for_each_set_partition(n, f)` | 要素 $0,\ldots,n-1$ の集合分割。各要素のグループ番号を初出順に付けた列 |

## 列挙に渡す列の形式と順序

- 組合せは狭義昇順の添字列です。辞書順の最初は `{0, ..., k-1}`、最後は `{n-k, ..., n-1}` です。
- ビットマスクは $i$ 番目のビットが要素 $i$ に対応します。順序は辞書順ではなく、整数の昇順です。
- Gray code の配列は常に昇順に整列しています。連続する 2 つの選び方は、1 つ取り除いて 1 つ加えた関係です。順序は辞書順でも整数順でもありません。
- ペアリングは長さ $n$ の平坦な列です。`a[2*i]` と `a[2*i+1]` が同じペアで、小さい方が前です。ペア同士は先頭の昇順に並びます。`for_each_pairing`、`next_pairing`、`pairing_rank` の順序はこの列の辞書順です。
- 部分ペアリングは、選んだペアだけを同じ形式で並べた長さ $2\cdot\mathrm{pairs}$ の列です。訪問順は規定しません。
- 空入力の扱いは次のとおりです。

| 呼び出し | 結果 |
| --- | --- |
| `k = 0` の組合せ、重複組合せ、部分順列 | 空の列を 1 回訪問 |
| `for_each_pairing(0, f)` | 空の列を 1 回訪問 |
| `for_each_partial_pairing(n, 0, f)` | 空の列を 1 回訪問 |
| `for_each_cartesian_product({}, f)` | 空の列を 1 回訪問 |
| `for_each_integer_partition(0, f)`、`for_each_composition(0, f)`、`for_each_set_partition(0, f)` | 空の列を 1 回訪問 |
| `for_each_composition(n, 0, f)`、`for_each_weak_composition(n, 0, f)` | $n=0$ のとき空の列を 1 回、$n>0$ なら訪問なし |
| 選べない場合（$k>n$、奇数の $n$ のペアリング、`pairs` が $\lfloor n/2\rfloor$ 超、`sizes` に 0 を含む直積、$n<k$ の正の合成） | 訪問なしで `true` |

## 訪問関数

- 訪問関数の戻り値は `void` または `bool` に限ります。他の型はコンパイルエラーです。
- `bool` を返す関数が `false` を返すと列挙を打ち切り、`for_each_*` が `false` を返します。最後まで進む、または訪問がなければ `true` です。
- 列挙中は同じ配列を使い回します。引数の参照を保存せず、必要なら複製してください。
- `for_each_pairing(n, add, undo, f)` は、探索を打ち切っても追加済みのペアすべてに `undo` を呼び、状態を戻してから返ります。訪問関数が例外を投げた場合は戻りません。
- `n` と `k` などが負なら `std::invalid_argument` です。

## 制約と計算量

### 入力の前提

- `next_combination`、`prev_combination`、`next_pairing`、`prev_pairing` は、有効な配列を渡す前提で、入力の検査をしません。有効かどうかは `is_valid_combination`、`is_valid_pairing` で確かめられます。端では配列を変更せず `false` を返します。
- `next_pairing` は長さ 4 未満または奇数の配列に `false` を返します。
- マスク版は $0\le n\le64$ です。$n=0$ と $n=64$ も扱えます。`next_combination_mask` は符号なし整数型で、64 ビット以下のものだけを受け取ります。$n$ がその型の幅を超える、またはマスクが下位 $n$ ビットの外に 1 を持つと `std::invalid_argument` です。
- `first_combination(n, k)`、`last_combination(n, k)`、`first_combination_mask`、`combination_unrank` は $0\le k\le n$ を要求し、満たさないと `std::invalid_argument` です。`first_pairing`、`last_pairing` と `pairing_unrank` は偶数の非負の $n$ が必要です。
- `combination_rank`、`pairing_rank` は有効でない列を `std::invalid_argument` にします。
- `for_each_combination(n, k, f)` は $k>n$ で例外にせず、訪問なしです。

### 順位と個数の例外

| 例外 | 起きる場面 |
| --- | --- |
| `std::overflow_error` | `count_combinations`、`count_pairings`、`combination_rank`、`pairing_rank` の結果が `Int` に収まらない |
| `std::out_of_range` | `combination_unrank`、`pairing_unrank` に負の順位、または個数以上の順位を渡した |
| `std::invalid_argument` | 有効でない配列、負のサイズ、$k>n$ のマスク版や `first_combination` など |

- `count_combinations` は範囲外の選び方（$k<0$ や $k>n$）に 0 を返します。例外ではありません。
- 既定の `Int` は `long long` です。`unsigned __int128` などを明示すると、128 ビット幅まで扱えます。`unrank` には `Int` の既定がなく、`rank` の型を使います。
- `unsigned __int128` は GNU 拡張を有効にしたコンパイルで使います。
- 128 ビット幅でも収まらない総数を持つ $(n,k)$ に対し、順位が収まる範囲なら `combination_rank` と `combination_unrank` は使えます。
- `count_pairings<unsigned __int128>` は $n=56$ まで、$n=58$ で `std::overflow_error` です。`pairing_rank` は、末尾 64 要素より前が恒等のときだけ収まり得ます。そうでなければ `std::overflow_error` です。

### 時間と追加空間

二項係数は [binom_exact](binom_exact.md) と同じ内部実装で、1 回に $O(\min(k,n-k)+1)$ 時間かかります。

| 操作 | 時間 | 追加空間 |
| --- | --- | --- |
| `next_combination`、`prev_combination` | 1 回最悪 $O(k)$ | $O(1)$ |
| `for_each_combination` | 出力数 $\times$ 最悪 $O(k)$ | $O(k)$ |
| マスク版の 1 回の更新 | $O(1)$ | $O(1)$ |
| Gray code の 1 回の更新 | 最悪 $O(k)$。配列の書き換えは隣り合う高々 2 箇所 | $O(k)$ |
| `for_each_pairing`（$n\le64$） | 探索木の大きさに比例。ペアリング数の定数倍 | $O(n)$ |
| `for_each_pairing`（$n>64$）、`for_each_partial_pairing` | 出力数に依存 | $O(n)$ |
| `next_pairing`、`prev_pairing` | 末尾の更新長 $s$ で $O(s)$。全列挙で償却 $O(1)$ | [next_pairing](next_pairing.md) を参照 |
| `count_combinations` | $O(\min(k,n-k)+1)$ | $O(1)$ |
| `combination_rank` | 通常 $O(k^2)$。総数が 128 ビットを超える場合は最悪 $O(k^3)$ | $O(1)$ |
| `combination_unrank` | 通常 $O(k^2\log n)$。総数が 128 ビットを超える場合はさらに増える | 出力 $O(k)$ |
| `count_pairings`、`pairing_rank`、`pairing_unrank` | $O(n)$ | 出力 $O(n)$ |
| その他の列挙 | 出力数に応じる。1 回の更新は列の長さ以下 | 出力 $O(\text{列の長さ})$ |

`combination_rank` は各要素で二項係数を 1 回か 2 回求め、`combination_unrank` は各位置で二分探索をしながら求めます。そのため $k$ が大きいときは順位の計算が列挙より重くなります。

## Verify

AtCoder の公開サンプルで確認します。

- [ABC236 D](https://atcoder.jp/contests/abc236/tasks/abc236_d): `for_each_pairing(n, add, undo, f)`
- [ABC263 C](https://atcoder.jp/contests/abc263/tasks/abc263_c): `next_combination`
- [ABC318 D](https://atcoder.jp/contests/abc318/tasks/abc318_d): `for_each_partial_pairing(n, pairs, f)`
- [ABC367 C](https://atcoder.jp/contests/abc367/tasks/abc367_c): `for_each_cartesian_product`
- [ABC386 E](https://atcoder.jp/contests/abc386/tasks/abc386_e): `for_each_combination_gray`
