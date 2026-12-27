---
title: NDArray
documentation_of: //DataStructure/NDArray.hpp
---

## 概要

次元数 $D$ が決まっていて、各軸の長さを実行時に決められる多次元配列です。`Array2D<T>`（2 次元）、`Array3D<T>`（3 次元）、一般の `ArrayND<T, D>` があります。要素は 1 本の `std::vector<T>` に行優先（最後の軸が連続）で並ぶので、`std::vector<std::vector<T>>` より確保が少なく、DP 表や 3 次元の累積和を素直に書けます。`#include "DataStructure/NDArray.hpp"` で使え、C++17 以降が必要です。

| やりたいこと | 使うもの |
| --- | --- |
| $H \times W$ の表を作る | `Array2D<T> a(h, w)`（すべて `T()`）、`Array2D<T> a(h, w, x)`（すべて `x`） |
| $X \times Y \times Z$ の表を作る | `Array3D<T> a(x, y, z)`、`Array3D<T> a(x, y, z, v)` |
| 要素を読み書きする | `a(i, j)`、`a(i, j, k)` |
| 1 行を取り出して続けて読み書きする（2 次元のみ） | `a.row(i)`（コピーせず参照する） |
| 1 列を取り出す（2 次元のみ） | `a.column(j)`（`std::vector<T>` のコピー） |
| 平坦な添字と座標を相互に変換する | `a.index(i, j)`、`a.position(k)` |
| 全要素を同じ値にする | `a.fill(x)` |

近い道具との使い分けです。

| 目的 | 使うもの |
| --- | --- |
| 行ごとに長さが違う、行単位で入れ替える | `std::vector<std::vector<T>>` |
| 2 次元・3 次元の区間和を求める（累積和） | [PrefixSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum2D.hpp.html) か、下の使用例のように `Array3D` で自分で作る |
| 長方形への加算をまとめて行う | [Imos2D](https://mkr33m.github.io/mkreem_library/DataStructure/Imos2D.hpp.html) |
| 文字の盤面を扱う（最短路、連結成分など） | [Grid](https://mkr33m.github.io/mkreem_library/String/Grid.hpp.html) |

## 使用例

作成、添字、行と列、平坦な添字の変換です。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/NDArray.hpp"

int main() {
    Array2D<int> a(2, 3);  // 2 行 3 列。すべて 0
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 3; ++j) a(i, j) = 10 * i + j;
    // a = [0 1 2]
    //     [10 11 12]

    std::cout << a.size() << ' ' << a.size(0) << ' ' << a.size(1) << '\n';
    std::cout << a.index(1, 2) << ' ' << a[5] << '\n';  // 行優先。a[k] は平坦な k 番目
    auto pos = a.position(4);
    std::cout << pos[0] << ' ' << pos[1] << '\n';

    auto r = a.row(1);  // 参照。r[0] = 99 は a に反映される
    r[0] = 99;
    std::vector<int> c = a.column(0);  // コピー。c を変えても a は変わらない
    c[0] = -1;
    std::cout << a(1, 0) << ' ' << a(0, 0) << ' ' << c[1] << '\n';

    Array3D<long long> t(2, 3, 4, 7);  // 最後の引数が初期値
    std::cout << t.size() << ' ' << t[23] << '\n';
}
```

結果です。

```text
6 2 3
5 12
1 1
99 0 99
24 7
```

次は 0/1 ナップサックの DP です。`dp.row(i)` で前の行と次の行を取り、行内を添字 1 つで読み書きします（`DPL_1_B` と同じ形です）。

```cpp
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>
#include "DataStructure/NDArray.hpp"

int main() {
    // (価値, 重さ)
    const std::vector<std::pair<int, int> > items = { {4, 2}, {5, 2}, {2, 1}, {8, 3} };
    const int n = items.size(), cap = 5;
    Array2D<int> dp(n + 1, cap + 1, 0);  // dp(i, w): 先頭 i 個から重さ w 以下で選ぶ最大価値
    for (int i = 0; i < n; ++i) {
        auto prev = dp.row(i), next = dp.row(i + 1);
        auto [value, weight] = items[i];
        for (int w = 0; w <= cap; ++w) {
            next[w] = prev[w];
            if (weight <= w) next[w] = std::max(next[w], prev[w - weight] + value);
        }
    }
    for (int w = 0; w <= cap; ++w) std::cout << dp(n, w) << " \n"[w == cap];
    std::cout << dp(n, cap) << '\n';
}
```

結果です。

```text
0 2 5 8 10 13
13
```

3 次元の累積和は、各軸に値 $0$ の層を 1 枚足すと、添字の場合分けなしで書けます。`Array3D<long long> sum(n + 1, n + 1, n + 1)` を作り、$1$ 始まりの $(x, y, z)$ に「原点から $(x, y, z)$ までの直方体の和」を入れます。任意の直方体の和は、この値 8 個の包除原理で求まります（`ABC366 D` と同じ形です）。

## API

`A` は `ArrayND<T, D>` です。`Array2D<T>` は `ArrayND<T, 2>`、`Array3D<T>` は `ArrayND<T, 3>` の別名です。`value_type` は `T`、`shape_type` は `std::array<int, D>` です。

### 構築

| 書き方 | 内容 |
| --- | --- |
| `A()` | 空の配列。`size()` は $0$、各軸の長さも $0$ |
| `A(n_0, ..., n_{D-1})` | 各軸の長さを $D$ 個の整数で指定する。要素は `T()` で値初期化される |
| `A(n_0, ..., n_{D-1}, x)` | 同じ長さの指定に加え、最後の引数 `x` ですべての要素を初期化する。`x` は `T` に変換できる値 |
| `A(shape)`、`A(shape, x)` | `shape` は `std::array<int, D>` |
| `A({n_0, ..., n_{D-1}})`、`A({n_0, ..., n_{D-1}}, x)` | 波括弧で長さを並べる書き方 |

各軸を個別の引数で渡す場合、長さの引数は整数型ならどれでも、軸ごとに型が違っていても構いません。波括弧の形状指定（`A({n_0, ..., n_{D-1}})`）は `int` の配列として受けるので、`long long` などの変数からは `int` への縮小変換になりコンパイルできません。`std::vector` の `(個数, 値)` と違い、`Array2D<int> a(h, w)` は $h \times w$ の表です。`D = 1` のときだけ `ArrayND<int, 1> a(4, 19)` が「長さ $4$、初期値 $19$」で、`std::vector` と同じ並びになります。

### 要素と形

| 関数 | 戻り値と内容 |
| --- | --- |
| `a(i_0, ..., i_{D-1})`、`a(pos)` | `T&`（`const` 版は `const T&`）。`pos` は `std::array<int, D>`。各添字は整数型 |
| `a[k]` | 平坦な $k$ 番目の要素への参照。`Array2D` でも **`a[i]` は第 $i$ 行ではない** |
| `a.index(i_0, ..., i_{D-1})`、`a.index(pos)` | `std::size_t`。平坦な添字。$D=2$ なら $i_0 \cdot \mathrm{size}(1) + i_1$、$D=3$ なら $(i_0 \cdot \mathrm{size}(1) + i_1) \cdot \mathrm{size}(2) + i_2$（行優先） |
| `a.position(k)` | `std::array<int, D>`（各成分が `int`）。`index` の逆変換 |
| `a.shape()` | `std::array<int, D>`（コピー） |
| `a.size()` | `std::size_t`。総要素数 |
| `a.size(axis)` | `int`。軸 `axis`（$0$ 始まり）の長さ |
| `a.empty()` | 総要素数が $0$ か |
| `a.data()`、`a.begin()`、`a.end()` | 連続領域の先頭、平坦な走査。行優先の順 |
| `a.fill(x)` | すべての要素を `x` にする |

### 行と列（2 次元のみ）

| 関数 | 戻り値と内容 |
| --- | --- |
| `a.row(i)` | 第 $i$ 行を指す軽い参照（`Row<T>`、`const` の配列では `Row<const T>`）。`data()`、`begin()`、`end()`、`size()`、`empty()`、`operator[](j)` を持つ。要素は配列を共有する |
| `a.column(j)` | 第 $j$ 列を `std::vector<T>` にコピーして返す。`const` の配列からも呼べる |

`row` と `column` を `D != 2` で使うとコンパイルエラーです。

## 制約と例外

軸の長さと総要素数は構築時に検査され、範囲外を指す添字は `assert` で検査されます。2 つは別物です。

| 場面 | 条件 | 条件を外れたとき |
| --- | --- | --- |
| 次元数 | $D \ge 1$ | `static_assert` でコンパイルエラー |
| 構築 | 各軸の長さが $0$ 以上 `INT_MAX` 以下の整数 | `std::length_error` |
| 構築 | 総要素数が `std::vector<T>::max_size()` 以下 | `std::length_error`。メモリを確保できない場合は `std::bad_alloc` |
| 要素・`index` | 各軸の添字 $i_k$ が $0 \le i_k <$ `size(k)` | `assert` のみ。`NDEBUG` では未定義動作 |
| `position(k)` | $k <$ `size()` | 同上 |
| `a[k]` | $k <$ `size()` | 同上 |
| `size(axis)` | `axis` $< D$ | 同上 |
| `row(i)` | $0 \le i <$ `size(0)` | 同上 |
| `column(j)` | $0 \le j <$ `size(1)` | 同上 |
| `T` | `bool` 以外（`bool` は `static_assert` でコンパイルエラー） | `ArrayND<unsigned char, D>` を使う |

- 添字の検査は軸ごとです。幅 $3$ の表で `a(0, 3)` は平坦な位置では `a(1, 0)` に当たりますが、範囲外として扱います。負の添字も同様に範囲外です。
- どれかの軸の長さが $0$ なら、ほかの軸が `INT_MAX` でも総要素数は $0$ で、例外にはなりません（例: `ArrayND<int, 4> a(INT_MAX, INT_MAX, INT_MAX, 0)`）。すべての長さが正のときに積が `max_size()` を超えると例外です。

## 計算量

総要素数を $N$ とします。

| 操作 | 時間 |
| --- | --- |
| 構築、コピー構築 | $O(D + N)$ |
| `fill` | $O(N)$ |
| ムーブ構築、`swap` | 形状の交換で $O(D)$ |
| 代入 | コピー代入は $O(D + N)$ に加えて旧要素の破棄、ムーブ代入は $O(D)$ に加えて旧要素の破棄 |
| `a(i, j, ...)`、`index` | $O(D)$ |
| `position` | $O(D)$（除算を $D-1$ 回使う） |
| `a[k]`、`row`、行の `operator[]` | $O(1)$ |
| `column` | $O(H)$（$H$ は行数） |

空間は $N$ 個の `T` と $D$ 個の `int` です。

## 注意点

- 平坦な添字は `std::size_t` です。`a.index(i, j)` の戻り値や `a.size()` を `int` に入れる前に、その値が `int` に収まるか確かめてください。`a.position(k)` は各成分が `int` の配列を返すので、成分を `int` に入れる際の縮小は起きません。
- `row` が返す参照は配列を指すだけで、所有しません。元の配列が破棄されたり、代入で置き換えられたりしたら使えません。一時オブジェクトからは取り出せない（`Array2D<int>(3, 4).row(0)` はコンパイルエラー）ようになっています。`column` の結果はコピーなので、あとで配列を変更しても影響を受けません。
- `a.row(i)` は `auto` で受けるのが簡単です。同じ式で 2 行取るときは `auto prev = dp.row(i), next = dp.row(i + 1);` のように書けます。
- 幅 $0$ の `Array2D<int> c(3, 0)` では `c.row(2).empty()` が真で、`begin() == end()` です。行数 $0$ の配列に `row` を呼ぶと `assert` に引っかかります。
- ムーブした元の配列は、既定構築と同じ空の配列（形も全軸 $0$）になります。コピー代入が途中で例外を投げた場合、代入先は元の形のまま残ります。
- `shape()` は毎回コピーを返します。軸の長さだけが欲しいときは `size(axis)` が軽いです。
- 初期値を与えない構築は `T()` で埋めるので、`T` はデフォルト構築できる型にします。初期値を与える構築は `T` のコピーを使います。`std::unique_ptr` のようなコピーできない型は、初期値なしの構築なら使えます。

## Verify

- [`tests/verify/ndarray/DPL_1_B.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/ndarray/DPL_1_B.test.cpp.html): [AOJ DPL_1_B](https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=DPL_1_B)。`Array2D<int>` の `row` で前後の行を取り、ナップサック DP を更新します。
- [`tests/verify/ndarray/abc366_d.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/ndarray/abc366_d.test.cpp.html): [AtCoder ABC366 D](https://atcoder.jp/contests/abc366/tasks/abc366_d)。`Array3D<long long>` で 3 次元累積和を作り、各クエリを包除原理で答えます。

回帰テスト `tests/ndarray.cpp` は、`1, 2, 3, 4, 6, 9` 次元の乱択で `index` と `position` の往復、平坦な位置と `data()` の対応を確かめます。軸の長さが $0$ の配列、負数や `INT_MAX` 超の長さ、総要素数の溢れ、ムーブ・コピー代入の後の状態も固定の例で確かめます。
