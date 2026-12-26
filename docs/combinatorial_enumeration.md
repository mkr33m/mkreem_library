---
title: combinatorial_enumeration
documentation_of: //Algorithm/combinatorial_enumeration.hpp
---

## 概要

組合せ、ペアリング、重複組合せ、部分順列、直積、整数分割、合成、集合分割を列挙します。組合せとペアリングは、次・前の列への更新、辞書順の順位、順位からの復元にも対応します。`Algorithm/combinatorial_enumeration.hpp` を include するだけで、組合せとペアリングの両方を利用できます。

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

`add(x, y)` はペアを決めた直後、`undo(x, y)` は探索を戻すときに呼ばれます。訪問関数の引数は、`a[2*i]` と `a[2*i+1]` が同じペアの長さ $n$ の列で、呼ばれた時点で `a` のすべてのペアに `add` 済みです。`undo` は `add` と逆の順（直近に追加したペアから）に呼ばれます。早期終了しても、追加済みのペアすべてに `undo` が呼ばれて元の状態に戻ります。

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

部分ペアリングは、$n$ 人から `pairs` 組を選びます。余った人は列に含まれません。`pairs` を省くと、0 組から $\lfloor n/2\rfloor$ 組までのすべてです。`pairs = 0` は空の列を 1 回だけ訪問します。訪問順は、未使用の最小要素を余らせる枝が先なので、一般に辞書順とは限りません。$n=2\cdot\mathrm{pairs}$ なら余らせる要素がないので辞書順で、$n=4$、`pairs = 2` では `01 23`、`02 13`、`03 12` の順です。

```cpp
#include <iostream>
#include <vector>
#include "Algorithm/combinatorial_enumeration.hpp"

int main() {
    int exact = 0, all = 0;
    for_each_partial_pairing(4, 1, [&](const auto&) { ++exact; });
    for_each_partial_pairing(4, [&](const auto&) { ++all; });
    std::cout << exact << ' ' << all << '\n';
    // 6 10

    for_each_partial_pairing(4, 1, [](const std::vector<int>& a) {
        std::cout << a[0] << a[1] << '\n';
    });
    // 23
    // 12
    // 13
    // 01
    // 02
    // 03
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
- 部分ペアリングは、選んだペアだけを同じ形式で並べた長さ $2\cdot\mathrm{pairs}$ の列です。訪問順は、未使用の最小要素を余らせる枝が可能ならそれを先に、次にその最小要素の相手を小さい順に選ぶ DFS の順です。
- 空入力と、選べない場合の扱いは次の 2 つの表のとおりです。

空の列を訪問する場合です。

| 呼び出し | 結果 |
| --- | --- |
| `k = 0` の組合せ（固定長、マスク、Gray を含む）、重複組合せ、部分順列 | 空の列を 1 回訪問 |
| `for_each_pairing(0, f)` | 空の列を 1 回訪問 |
| `for_each_partial_pairing(n, 0, f)` | 空の列を 1 回訪問（$n>64$ でも同じ） |
| `for_each_partial_pairing(n, f)` | 空の列を最初に 1 回訪問。$n=0$ ならそれだけ |
| `for_each_cartesian_product({}, f)` | 空の列を 1 回訪問 |
| `for_each_integer_partition(0, f)`、`for_each_composition(0, f)`、`for_each_set_partition(0, f)` | 空の列を 1 回訪問 |
| `for_each_composition(n, 0, f)`、`for_each_weak_composition(n, 0, f)` | $n=0$ のとき空の列を 1 回、$n>0$ なら訪問なし |

選べない場合は、どれも例外にせず訪問なしで `true` を返します。

| 呼び出し | 訪問なしになる条件 |
| --- | --- |
| 通常の組合せ（固定長、マスク、Gray を含む）、部分順列 | $k>n$ |
| 重複組合せ | $k>n$ でも有効。$n=0$ かつ $k>0$ のときだけ訪問なし |
| `for_each_pairing` | $n$ が奇数 |
| `for_each_partial_pairing(n, pairs, f)` | `pairs` が $\lfloor n/2\rfloor$ 超 |
| `for_each_cartesian_product` | `sizes` に 0 を含む |
| `for_each_composition(n, k, f)` | $n<k$ |
| `for_each_composition(n, 0, f)`、`for_each_weak_composition(n, 0, f)` | $n>0$ |

例外になる場合は、次の「入力の前提」と「順位と個数の例外」を見てください。

## 訪問関数

- 訪問関数の戻り値は `void` または `bool` に限ります。他の型はコンパイルエラーです。
- `bool` を返す関数が `false` を返すと列挙を打ち切り、`for_each_*` が `false` を返します。最後まで進む、または訪問がなければ `true` です。
- 列挙中は同じ配列を使い回します。引数の参照を保存せず、必要なら複製してください。
- `for_each_pairing(n, add, undo, f)` は、探索を打ち切っても追加済みのペアすべてに `undo` を `add` と逆の順に呼び、状態を戻してから返ります。$n$ の大小による違いはありません。訪問関数が例外を投げた場合は `undo` を呼ばず、戻りません。
- `for_each_*` に負の `n`、`k`、`pairs`、`sizes` の要素を渡すと `std::invalid_argument` です。

## 制約と計算量

### 入力の前提

- `next_combination`、`prev_combination`、`next_pairing`、`prev_pairing` の配列版は、有効な配列を渡す前提で、入力の検査をしません。有効かどうかは `is_valid_combination`、`is_valid_pairing` で確かめられます。端では配列を変更せず `false` を返します。
- 配列を受け取る関数のうち、有効でない配列に `std::invalid_argument` を投げるのは `combination_rank` と `pairing_rank` です。
- `next_pairing` は長さ 4 未満または奇数の配列に `false` を返します。
- マスク版は $0\le n\le64$ です。$n=0$ と $n=64$ も扱えます。$n>64$ なら、マスク版は `for_each_combination_mask` を含めて `std::invalid_argument` です。
- `next_combination_mask`、`prev_combination_mask` は符号なし整数型で、64 ビット以下のものだけを受け取ります。$n$ がその型の幅を超える、またはマスクが下位 $n$ ビットの外に 1 を持つと `std::invalid_argument` です。
- `first_combination`、`last_combination`、`first_combination_mask`、`last_combination_mask`、`combination_unrank` は $0\le k\le n$ を要求し、満たさないと `std::invalid_argument` です。`for_each_combination_mask` は $k>n$ で例外にせず、訪問なしです。
- `first_pairing`、`last_pairing` と `pairing_unrank` は偶数の非負の $n$ が必要です。
- `for_each_combination`（固定長を含む）と `for_each_combination_gray` も、$k>n$ で例外にせず訪問なしです。

### 順位と個数の例外

| 例外 | 起きる場面 |
| --- | --- |
| `std::overflow_error` | `count_combinations`、`count_pairings`、`combination_rank`、`pairing_rank` の結果が `Int` に収まらない |
| `std::out_of_range` | `combination_unrank`、`pairing_unrank` に負の順位、または個数以上の順位を渡した |
| `std::invalid_argument` | `combination_rank`、`pairing_rank` に渡した有効でない配列。負のサイズ。`first_*`、`last_*`、`combination_unrank` の $k>n$ や奇数の $n$。$n>64$ のマスク版。有効でないマスクや幅を渡した `next_combination_mask`、`prev_combination_mask` |

- `count_combinations` は範囲外の選び方（$k<0$ や $k>n$）に 0 を返します。例外ではありません。
- 既定の `Int` は `long long` です。`unsigned __int128` などを明示すると、128 ビット幅まで扱えます。`unrank` には `Int` の既定がなく、`rank` の型を使います。
- `unsigned __int128` は GNU 拡張を有効にしたコンパイルで使います。
- 128 ビット幅でも収まらない総数を持つ $(n,k)$ に対し、順位が収まる範囲なら `combination_rank` と `combination_unrank` は使えます。
- `count_pairings<unsigned __int128>` は $n=56$ まで、$n=58$ で `std::overflow_error` です。`pairing_rank` は、末尾 64 要素より前が恒等のときだけ収まり得ます。そうでなければ `std::overflow_error` です。

### 時間と追加空間

時間は、訪問関数、`add`、`undo` の実行時間を除いて数えます。出力列は訪問関数に渡す列や戻り値の列、作業領域はそれ以外に必要な領域です。二項係数は [binom_exact](https://mkr33m.github.io/mkreem_library/Math/detail/binom_exact.hpp.html) と同じ内部実装で、1 回に時間 $O(\min(k,n-k)+1)$、作業領域 $O(1)$ です。

#### 組合せとペアリングの列挙と更新

| 操作 | 時間 | 出力列 | 作業領域 |
| --- | --- | --- | --- |
| `next_combination`、`prev_combination` | 1 回最悪 $O(k+1)$。`next` は全列挙で償却 $O(1+k/(n-k+1))$ | 渡した配列を更新 | $O(1)$ |
| `is_valid_combination` | $O(k+1)$ | なし | $O(1)$ |
| `first_combination`、`last_combination` | $O(k+1)$ | $O(k+1)$ | $O(1)$ |
| `for_each_combination` | 準備 $O(k+1)$。全列挙では、これに出力数 $\times$ `next` の償却 $O(1+k/(n-k+1))$ を加える | $O(k+1)$ | $O(1)$ |
| マスク版の `first`、`last`、`next`、`prev`、`for_each` の 1 回の更新 | $O(1)$ | 64 ビット整数 | $O(1)$ |
| `for_each_combination_gray` | 準備 $O(k+1)$。1 回の更新は最悪 $O(k+1)$。配列の書き換えは隣り合う高々 2 箇所 | $O(k+1)$ | $O(1)$ |
| `first_pairing`、`last_pairing` | $O(n+1)$ | $O(n+1)$ | $O(1)$ |
| `is_valid_pairing` | $O(n+1)$ | なし | $n\le64$ なら $O(1)$。$n>64$ なら使用済み配列 $O(n)$ |
| `next_pairing`、`prev_pairing` | 調べた接尾辞長 $s$ で $O(s)$。全列挙で償却 $O(1)$ | 渡した配列を更新 | $n\le64$ なら $O(1)$。$n>64$ なら $O(s)$ |
| 組数ありで $n\le64$（`for_each_pairing`、`for_each_partial_pairing(n, pairs, f)`） | 初期化 $O(\mathrm{pairs}+1)$。以降は出力数に比例 | 長さ $2\cdot\mathrm{pairs}$。`for_each_pairing` なら $n$ | $O(1)$。再帰の深さは高々 $n-\mathrm{pairs}$（$\mathrm{pairs}\ge1$ なら 63 以下）。`for_each_pairing` は高々 $n/2$（32 以下） |
| 組数ありで $n>64$（`for_each_pairing`、`for_each_partial_pairing(n, pairs, f)`） | 初期化 $O(n+1)$。以降は出力数に比例 | 長さ $2\cdot\mathrm{pairs}$。`for_each_pairing` なら $n$ | $O(n)$。再帰は使わない。`pairs` が小さくても $O(n)$ |
| `for_each_partial_pairing(n, f)`（$n$ によらず） | 初期化 $O(n+1)$。以降は出力数に比例 | 長さ 0 から $2\lfloor n/2\rfloor$ | $O(n)$。再帰は使わない。$n\le64$ でも $O(n)$ |

`next_pairing`、`prev_pairing` の $s$ は、更新位置を探すために調べた接尾辞の長さで、これ以上ないと分かって `false` を返す場合の全体 $n$ も含みます。実際に書き換えた長さではありません。

#### ペアリング列挙の方式

`for_each_pairing` と `for_each_partial_pairing` は、どれも未使用の最小要素について「余らせる」か「相手を選ぶ」かを決める DFS です。余らせる枝が先で、相手は小さい順です。余らせる要素がない（`for_each_pairing`、または $n=2\cdot\mathrm{pairs}$）ときは、辞書順になります。例えば $n=4$、`pairs = 2` では `01 23`、`02 13`、`03 12` の順です。内部の実装は条件で 3 通りに分かれます。

| 呼び出し | 方式 |
| --- | --- |
| 組数あり、$n\le64$ | 未使用の要素を 64 ビットのマスクで持つ再帰 DFS。余らせる要素がないときは、残り 4 要素になった時点で、残りの 3 通りのペアリングを直接訪問する |
| 組数あり、$n>64$ | 再帰を使わない DFS。未使用の添字を単方向リストで持ち、明示的なスタックで戻る |
| 組数なし | $n$ に関わらず、上の $n>64$ と同じ方式 |

- 組数ありで $n=64$ までがマスク、$n=65$ からがリストです。同じ組数指定でマスクとリストの両経路を比べると、訪問する列と順序は同じです。組数指定なしと組数ありは訪問する列の集合が異なります。例えば $n=4$ で、組数なしは 10 通り、`pairs = 1` は 6 通りです。
- `pairs = 0` は、$n\le64$ なら空の列を 1 回訪問して返ります。$n>64$ でも訪問は 1 回ですが、リストの準備に $O(n)$ かかります。
- 組数なしは、空の列（0 組）から始まります。余らせる枝が先なので、組数の少ないものから順に並ぶわけではありません。
- どの探索木の節点も、必ず訪問する列に到達します。節点数は出力数の定数倍に収まるので、時間は出力数に比例します。
- 訪問関数が `false` を返すと、$n$ の大小に関わらず、`for_each_pairing(n, add, undo, f)` は追加済みのペアに `undo` を逆順に呼んでから `false` を返します。

#### 個数と順位

| 操作 | 時間 | 出力列 | 作業領域 |
| --- | --- | --- | --- |
| `count_combinations` | $O(\min(k,n-k)+1)$ | なし | $O(1)$ |
| `combination_rank` | 入力検査込みで通常 $O((k+1)^2)$。保守的な上界は $O((k+1)^3)$ | なし | $O(1)$ |
| `combination_unrank` | 通常 $O((k+1)^2\log(n+2))$。保守的な上界は $O((k+1)^3\log(n+2))$ | $O(k)$ | $O(1)$ |
| `count_pairings` | $O(n+1)$ | なし | $O(1)$ |
| `pairing_rank` | 入力検査込みで $O(n+1)$ | なし | $n>64$ なら使用済み配列 $O(n)$。$n\le64$ なら定数 |
| `pairing_unrank` | $O(n+1)$ | $O(n)$ | $O(1)$ |

- 通常の `combination_rank` は、各要素で二項係数を高々 2 回求めます。`combination_unrank` は、各位置で $O(\log(n+2))$ 回の二分探索をし、1 回ごとに二項係数を求めます。
- 残りの組合せの総数が 128 ビットを超えると、差の計算に使えません。このとき先頭の一部から $j$ 個選ぶ場合に分け、最大 $k$ 組の二項係数の積を加算することがあります。1 回の計算が $O((k+1)^2)$ に増えるため、上の保守的な上界になります。
- `pairing_rank` と `pairing_unrank` では、各桁でのビット操作が最大 64 要素の範囲だけなので、1 桁は $O(1)$ です。

#### その他の列挙

$m$ は `sizes` の長さです。更新 1 回の時間は最悪の場合で、出力の長さだけでなく $n$ などに比例するものがあります。整数分割と項数を決めない合成は、1 回の更新で長さが大きく変わります。

| 操作 | 準備 | 更新 1 回（最悪） | 出力列 | 作業領域 |
| --- | --- | --- | --- | --- |
| `for_each_combination_with_repetition` | $O(k+1)$ | $O(k+1)$ | $O(k+1)$ | $O(1)$ |
| `for_each_partial_permutation`（$k<n$） | $O(n+k)$ | 探索木を戻る段数に比例して $O(k)$。節点数は出力数の 2 倍以下で、全体は $O(n+k+\text{出力数})$ | $O(k)$ | $O(n+k)$ |
| `for_each_partial_permutation`（$k=n$） | $O(n)$ | `std::next_permutation` で $O(n)$ | $O(n)$ | $O(1)$ |
| `for_each_cartesian_product` | $O(m+1)$ | $O(m+1)$ | $O(m)$ | $O(1)$ |
| `for_each_integer_partition` | $O(1)$ | $O(n+1)$ | 長さは最大 $n$ | $O(1)$ |
| `for_each_composition(n, k, f)`、`for_each_weak_composition` | $O(k+1)$ | $O(k+1)$ | $O(k+1)$ | $O(1)$ |
| `for_each_composition(n, f)` | $O(n+1)$ | $O(n+1)$ | 長さは最大 $n$ | $O(1)$ |
| `for_each_set_partition` | $O(n+1)$ | $O(n+1)$ | $O(n+1)$ | $O(n)$ |

`for_each_partial_permutation` は $k=0$ と $k>n$ なら $O(1)$ です。`for_each_cartesian_product` は、大きさ 1 の座標が並ぶと繰り上げが毎回その長さだけ続くため、償却 $O(1)$ にはなりません。

## Verify

AtCoder の公開サンプルで確認します。

- [ABC236 D](https://atcoder.jp/contests/abc236/tasks/abc236_d): `for_each_pairing(n, add, undo, f)`
- [ABC263 C](https://atcoder.jp/contests/abc263/tasks/abc263_c): `next_combination`
- [ABC318 D](https://atcoder.jp/contests/abc318/tasks/abc318_d): `for_each_partial_pairing(n, pairs, f)`
- [ABC367 C](https://atcoder.jp/contests/abc367/tasks/abc367_c): `for_each_cartesian_product`
- [ABC386 E](https://atcoder.jp/contests/abc386/tasks/abc386_e): `for_each_combination_gray`
