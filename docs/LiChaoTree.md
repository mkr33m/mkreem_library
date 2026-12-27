---
title: LiChaoTree
documentation_of: //DataStructure/LiChaoTree.hpp
---

## 概要

直線 $y = ax + b$ や線分を任意の順に追加しながら、与えた $x$ での最小値（または最大値）と、そのときの id を求める Li Chao Tree です。直線は `add_line`、線分は `add_segment`、問い合わせは `query` です。追加と問い合わせを自由に交互に行えます。

傾きが単調に並び、線分も使わないなら、[ConvexHullTrick](https://mkr33m.github.io/mkreem_library/DataStructure/ConvexHullTrick.hpp.html) の方が計算量が小さくなります（$x$ も単調なら、追加も問い合わせも償却 $O(1)$ です）。

`#include "DataStructure/LiChaoTree.hpp"` で使えます（C++17 以上）。内部で `__int128` を使うので GCC か Clang が必要です。テンプレート引数は `LiChaoTree<T = long long, bool Minimize = true>` で、`T` は 64 bit までの符号付き整数、`Minimize = false` で最大値を求めます。答えの型 `Answer` は `std::pair<__int128_t, int>` で `{値, id}` を表し、`query` の返り値は `std::optional<Answer>` です。

$x$ の定義域は、構築子で次のどちらかを選びます。

| 構築子 | 定義域 | 向く場面 |
| --- | --- | --- |
| `LiChaoTree(std::vector<T> coordinates)` | 渡した値（重複は取り除く） | 問い合わせる $x$ を先に全部読める。値が大きくても疎でもよい |
| `LiChaoTree(T lo, T hi)` | 整数 $[lo, hi)$ | $x$ を先読みできない、または範囲が連続していて決まっている |

どちらも同じ答えを返します。座標圧縮版は定義域の大きさ $W$ が異なる $x$ の個数なので、整数区間版（最大で $2^{64}-1$）より木が浅くなります。

## 使用例

座標圧縮版で、直線 2 本と線分 1 本を追加する例です。`__int128` は `std::cout` に直接出せないので、値が収まるなら `long long` に変換します。

```cpp
#include "DataStructure/LiChaoTree.hpp"
#include <iostream>
#include <vector>

int main() {
    // 問い合わせる x の候補を先に渡す
    LiChaoTree<long long> tree(std::vector<long long>{0, 2, 4, 6});
    tree.add_line(1, 0);             // id 0: y = x
    tree.add_line(-1, 6);            // id 1: y = -x + 6
    tree.add_segment(2, 6, 0, 1);    // id 2: x が [2, 6) のとき y = 1
    for (long long x : {0, 2, 4, 6, 5}) {
        if (auto ans = tree.query(x)) {
            std::cout << static_cast<long long>(ans->first) << ' ' << ans->second << '\n';
        } else {
            std::cout << "none\n";
        }
    }
    // 出力例
    // 0 0
    // 1 2
    // 1 2
    // 0 1
    // none
}
```

$x = 6$ は線分の右端で、$[2, 6)$ に含まれないので、直線だけで答えます。$x = 5$ は座標に含まれないので `std::nullopt` です。

整数区間版で、最大値を求める例です。

```cpp
#include "DataStructure/LiChaoTree.hpp"
#include <iostream>

int main() {
    LiChaoTree<long long, false> tree(-10, 11);   // 整数 x ∈ [-10, 11) の最大値
    tree.add_line(2, 1);                          // id 0: y = 2x + 1
    tree.add_line(-3, 4);                         // id 1: y = -3x + 4
    tree.add_segment(-10, 0, 0, 30);              // id 2: x ∈ [-10, 0) で y = 30
    for (long long x : {-5, 5, 10, 11}) {
        if (auto ans = tree.query(x)) {
            std::cout << static_cast<long long>(ans->first) << ' ' << ans->second << '\n';
        } else {
            std::cout << "none\n";
        }
    }
    // 出力例
    // 30 2
    // 11 0
    // 21 0
    // none
}
```

$x = 11$ は区間の右端 $hi$ で、定義域に含まれないので `std::nullopt` です。

## API

```cpp
template<class T = long long, bool Minimize = true>
class LiChaoTree {
public:
    using Answer = std::pair<__int128_t, int>;   // {値, id}

    explicit LiChaoTree(std::vector<T> coordinates);
    LiChaoTree(T lo, T hi);

    int add_line(T a, T b, int id = -1);
    int add_segment(T l, T r, T a, T b, int id = -1);
    std::optional<Answer> query(T x) const;

    void reserve(std::size_t node_count);
    void clear();
    bool empty() const;
    int node_count() const;
};
```

定義域の大きさを $W$ とします（座標圧縮版は異なる座標の個数、整数区間版は $hi - lo$）。

| 操作 | 内容 | 計算量 |
| --- | --- | --- |
| `LiChaoTree(coordinates)` | 座標を整列し、重複を取り除いて定義域にします。 | $O(n \log n)$ |
| `LiChaoTree(lo, hi)` | 整数 $[lo, hi)$ を定義域にします。`hi < lo` は `std::invalid_argument` です。`lo == hi` なら定義域が空です。 | $O(1)$ |
| `add_line(a, b, id)` | 定義域全体で $y = ax + b$ を追加します。割り当てた id を返します。 | $O(\log (W+2))$（節点配列の再確保を含めて償却） |
| `add_segment(l, r, a, b, id)` | 半開区間 $[l, r)$ の $x$ だけで $y = ax + b$ を追加します。割り当てた id を返します。 | $O(\log^2 (W+2))$（再確保を含めて償却） |
| `query(x)` | $x$ での最小値（`Minimize = false` なら最大値）と id を返します。 | $O(\log (W+2))$ |
| `reserve(node_count)` | 節点の領域を確保します。上限ではありません。 | 再確保が起きるときは $O(\text{既存の節点数}+1)$、通常は $O(1)$ |
| `clear()` | 追加した直線・線分をすべて消し、id の割り当ても 0 からに戻します。定義域は残ります。 | 高々節点数に比例 |
| `empty()` | 定義域の点に効く直線・線分が 1 本もなければ `true` です。登録された点を含まない区間への線分追加（座標圧縮版）や、定義域が空のときの追加では `true` のままです。 | $O(1)$ |
| `node_count()` | 使っている節点の数です。 | $O(1)$ |

## 定義域と線分

- **座標圧縮版**: 問い合わせは、渡した座標に含まれる $x$ だけに答えます。含まれない $x$ は `std::nullopt` です。線分の $l$、$r$ は座標に含まれていなくてもよく、$l \le x < r$ を満たす座標だけに効きます。
- **整数区間版**: $lo \le x < hi$ の整数を扱います。`hi` は含まれません。`LiChaoTree<long long> tree(LLONG_MIN, LLONG_MAX)` のように全範囲を指定しても使えますが、$x$ = `LLONG_MAX` は含まれません。線分は定義域と重なる部分だけが有効です。
- どちらも、定義域の外の $x$ や、その $x$ を覆う直線・線分がないときの `query` は `std::nullopt` です。直線が 1 本もないときも同じです。
- `add_segment(l, r, ...)` は $l < r$ の半開区間です。`r < l` は `std::invalid_argument` を投げ、`l == r` は何も追加しません。

## id

- `id` を省略（`-1`）すると、追加した順に 0, 1, 2, … が割り当てられます。何も効かない空の追加（定義域が空、`l == r` など）にも番号を使います。
- 最小値（最大値）を取る直線が複数あるときは、id が最も小さいものを返します。

## 注意点

- **桁あふれ**: 値 $ax + b$ は `__int128` で計算します。`T` が `long long` でも、$a$、$b$、$x$ が全範囲を取りうる場合に桁あふれしません。
- **型**: `T` は 64 bit までの符号付き整数で、`unsigned` や浮動小数点数を指定すると `static_assert` で止まります。答えの値は `__int128` なので、出力するときは `long long` に変換するか、自分で桁を出力します。
- **節点数**: 節点は必要になったときに作ります。直線 1 本につき新しい節点は高々 1 個、線分 1 本につき高々 $O(\log W)$ 個です。線分を多く追加するなら `reserve` で確保しておくと再確保を避けられます。
- **例外**: `std::invalid_argument`（定義域や線分の端が逆）のほか、節点数や追加回数が `int` の範囲を超えると `std::length_error` です。

## アルゴリズム

定義域を二分した木の各節点が、直線を高々 1 本持ちます。新しい直線は根から入り、節点の直線と、区間の左端・中点・右端で比べます。端で勝つ側が同じなら、勝つ方を残して終わります。そうでなければ、中点で勝つ直線を節点に残し、負けた直線を、勝ち得る側の子へ下ろします。2 本の直線は 1 回しか交わらないので、負けた直線が勝てるのは片側だけです。値が同じときは id の小さい方を勝ちとして比べるので、同値でも id の小さい直線が残ります。

`query` は根から $x$ を含む葉へ降りながら、通る節点の直線を比べて最良のものを選びます。線分は、区間を節点に分割して、各節点に直線として追加します。このため線分の追加は $O(\log^2 (W+2))$ です。

## 使われている問題

- [Library Checker - Line Add Get Min](https://judge.yosupo.jp/problem/line_add_get_min)（整数区間版）: [tests/verify/contest_bits_lines/line_add_get_min.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/contest_bits_lines/line_add_get_min.test.cpp)
- [Library Checker - Segment Add Get Min](https://judge.yosupo.jp/problem/segment_add_get_min)（座標圧縮版）: [tests/verify/contest_bits_lines/segment_add_get_min.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/contest_bits_lines/segment_add_get_min.test.cpp)

境界や全探索との比較は [tests/contest_bits_lines.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/contest_bits_lines.cpp) で確認しています。
