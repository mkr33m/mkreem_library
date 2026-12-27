---
title: Array
documentation_of: //Algorithm/Array.hpp
---

## 概要

配列を「値ごとの出現位置」に分けたり、指定した位置で切り分けたり、つなげたり、行と列を入れ替えたりする小さな関数の集まりです。`#include "Algorithm/Array.hpp"` で使え、C++17 以降が必要です。値を順位に置き換える [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) を内部で使うので、include すれば `compress` なども使えます。また [OccurrenceIndex](https://mkr33m.github.io/mkreem_library/Algorithm/OccurrenceIndex.hpp.html) も include するので、`OccurrenceIndex` もそのまま使えます。`occurrence_positions` の仕様は変わっていません。

| やりたいこと | 使うもの |
| --- | --- |
| 値ごとに、その値が現れる添字を昇順に集める | `occurrence_positions(a)` |
| 配列を指定した位置で切り分ける | `split_at(a, cuts)` |
| 複数の列を 1 本につなげる | `concatenate(rows)` |
| 行列の行と列を入れ替える | `transpose(rows)` |

近い道具との使い分けです。

| 目的 | 使うもの |
| --- | --- |
| 値を $0$ 始まりの順位に置き換えるだけ、元の値を二分探索で引く | [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) |
| 並べ替えの添字、逆順列、順列の合成・べき乗・交換回数 | [Permutation](https://mkr33m.github.io/mkreem_library/Algorithm/Permutation.hpp.html) |
| 静的な列に対し「区間 $[l, r)$ に値 $x$ が何回あるか」「$i$ 以降の次の $x$」「$k$ 番目の $x$」を何度も尋ねる | [OccurrenceIndex](https://mkr33m.github.io/mkreem_library/Algorithm/OccurrenceIndex.hpp.html)（`count`、`next`、`kth` など）。`occurrence_positions` の添字の一覧に自分で二分探索を書く必要はありません |
| 同じ値の連続を（値, 長さ）にまとめる | [RunLengthEncoding](https://mkr33m.github.io/mkreem_library/Algorithm/RunLengthEncoding.hpp.html) |
| 区間の和を何度も求める | [PrefixSum](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum.hpp.html) |

## 使用例

`occurrence_positions` は、異なる値の昇順の一覧と、各値が現れた添字の昇順の一覧を返します。ある値が区間 $[l, r)$ に何回現れるかは、その値の添字の一覧への二分探索で数えられます。

```cpp
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "Algorithm/Array.hpp"

int main() {
    std::vector<int> a = {3, 1, 3, 2, 1, 3};
    auto [keys, pos] = occurrence_positions(a);
    for (std::size_t k = 0; k < keys.size(); ++k) {
        std::cout << keys[k] << ':';
        for (int i : pos[k]) std::cout << ' ' << i;
        std::cout << '\n';
    }
    // 値 3 が区間 [1, 6) に何回現れるか
    const auto& p = pos.back();                       // keys.back() == 3
    std::cout << std::lower_bound(p.begin(), p.end(), 6)
               - std::lower_bound(p.begin(), p.end(), 1) << '\n';

    // 切り分けと連結。切れ目が重なる場合は空の列が残る
    std::string s = "abcdefg";
    std::vector<std::string> parts = split_at(s, {2, 2, 5});
    for (const std::string& t : parts) std::cout << '[' << t << ']';
    std::cout << '\n';
    std::cout << concatenate(parts) << '\n';

    // 転置
    std::vector<std::string> grid = {"abc", "def"};
    for (const std::string& col : transpose(grid)) std::cout << col << '\n';
}
```

結果です。

```text
1: 1 4
2: 3
3: 0 2 5
2
[ab][][cde][fg]
abcdefg
ad
be
cf
```

## API

`Sequence` は `std::vector<T>` や `std::string` などの列です。

| 関数 | 戻り値と内容 |
| --- | --- |
| `occurrence_positions(a)` | `std::pair<std::vector<T>, std::vector<std::vector<int>>>`。`first` は `a` の異なる値の昇順の一覧、`second[k]` は `first[k]` に等しい要素の添字の昇順の一覧。引数は `const std::vector<T>&` のみで、`T` は `<` で比較できる型 |
| `split_at(a, cuts)` | `cuts` は `std::vector<int>`。戻り値は `std::vector<Sequence>`。`cuts` の各値を境に `a` を切り分けた $\lvert\mathrm{cuts}\rvert+1$ 個の列。$k$ 個目は $[\mathrm{cuts}[k-1], \mathrm{cuts}[k])$（最初は先頭から、最後は末尾まで） |
| `concatenate(rows)` | `rows` は `std::vector<Sequence>`。戻り値は `Sequence`。`rows` の列を先頭から順に 1 本につなげたもの。`rows` が空なら空の列 |
| `transpose(rows)` | `rows` は `std::vector<Sequence>`。戻り値も `std::vector<Sequence>`。`result[j][i] == rows[i][j]`。`rows` が空なら空 |

### 制約と例外

| 関数 | 条件 | 条件を外れたとき |
| --- | --- | --- |
| `occurrence_positions` | `a.size()` が `INT_MAX` 以下 | `assert` のみ。`NDEBUG` では未定義動作 |
| `split_at` | `cuts` が非減少で、すべて $0$ 以上 $\lvert a\rvert$ 以下。`Sequence` は `size()`、ランダムアクセスの `begin()`、`end()` と、反復子の組から作るコンストラクタを持つ | `std::invalid_argument`。`a.size()` が `INT_MAX` を超えるときは `assert` のみ |
| `concatenate` | `Sequence` は `reserve`、`insert`、`max_size` を持つ（`std::vector`、`std::string` など） | 全体の長さが `max_size()` を超えると `std::length_error` |
| `transpose` | すべての行の長さが等しい。`Sequence` は `reserve`、`push_back` を持つ | 長さが違う行があると `std::invalid_argument` |

## 計算量

`a` の長さを $n$ とします。

| 関数 | 時間 |
| --- | --- |
| `occurrence_positions` | `compress` と同じ。整数で値域が $n$ に比べて狭いときや、昇順にすでに並んでいるときは $O(n)$、それ以外は $O(n \log n)$ 程度。そのあと $O(n)$ で添字を振り分ける |
| `split_at` | $O(n + \lvert\mathrm{cuts}\rvert)$（要素のコピーを含む） |
| `concatenate` | 空の行も数えて $O(1 + \text{行数} + \text{総要素数})$ |
| `transpose` | $H$ 行 $W$ 列で $O(1 + H + HW)$ |

## 注意点

- 添字は $0$ 始まりです。`split_at` の切れ目 `cuts[k]` は「その位置の手前で切る」意味で、半開区間 $[l, r)$ の境界と同じです。`cuts` が空なら、`a` 全体のコピーが 1 個入った列を返します。
- `split_at` は、切れ目が `0` や $\lvert a\rvert$ や同じ値の繰り返しのとき、空の列を残します。`concatenate(split_at(a, cuts)) == a` が常に成り立ちます。
- `split_at(a, cuts)` の `Sequence` は第 1 引数から決まります。文字列リテラルは渡せないので、`std::string` に入れてから渡します。
- `transpose` は、行が $0$ 個または幅が $0$ のとき、空の `std::vector` を返します。幅 $0$ の $H$ 行を転置すると $0$ 行になるので、転置を 2 回かけても行数は元に戻りません。
- `occurrence_positions` の添字は `int` です。値の数ぶんの `std::vector<int>` を持つので、空間は $O(n)$ です。値の異なる個数が多いときは、小さい `std::vector` が多数できます。
- 値ごとの添字の一覧そのものが欲しいときは `occurrence_positions` を使います。同じ列に対する個数・次/前の位置・$k$ 番目の問い合わせを繰り返すだけなら、一覧を作らず `OccurrenceIndex` を使うほうが簡単です。
- 等しい値に同じ順位を付けたいなら `compress` です。等しい値を元の順に並べて $0,\dots,n-1$ を振る安定な順位が欲しいときは、Permutation の `stable_ranks` を使います。

## Verify

- [`tests/verify/contest_array/abc248_d.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/contest_array/abc248_d.test.cpp.html): [AtCoder ABC248 D](https://atcoder.jp/contests/abc248/tasks/abc248_d)。`Algorithm/Array.hpp` を include し、同時に使える `OccurrenceIndex idx(a)` を作って、各クエリを `idx.count(l - 1, r, x)`（半開区間 $[l-1, r)$ での個数）で答えます。以前の手書きの二分探索は使っていません。詳しくは [OccurrenceIndex](https://mkr33m.github.io/mkreem_library/Algorithm/OccurrenceIndex.hpp.html) を見てください。

回帰テスト `tests/contest_array.cpp` は、`occurrence_positions` の昇順性と値の一致、`concatenate(split_at(a, {0, n / 2, n, n})) == a` を $n=0,\dots,42$ の乱択で確かめます。文字列の `transpose` は乱択ではなく、固定の例で確かめます。
