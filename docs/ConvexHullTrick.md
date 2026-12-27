---
title: ConvexHullTrick
documentation_of: //DataStructure/ConvexHullTrick.hpp
---

## 概要

直線 $y = ax + b$ を追加しながら、与えた $x$ での最小値（または最大値）と、そのときの直線の id を求める Convex Hull Trick です。遷移が $dp_i = \min_j (a_j x_i + b_j) + \dots$ の形になる DP で、傾き $a_j$ が単調に並ぶときに使います。直線は `add_line`、問い合わせは `query`、$x$ も単調に動くなら `query_increasing` と `query_decreasing` です。

傾きが任意の順で追加される場合や、$x$ の範囲を区切った線分を追加する場合は [LiChaoTree](https://mkr33m.github.io/mkreem_library/DataStructure/LiChaoTree.hpp.html) を使います。

`#include "DataStructure/ConvexHullTrick.hpp"` で使えます（C++17 以上）。内部で `__int128` を使うので GCC か Clang が必要です。テンプレート引数は `ConvexHullTrick<T = long long, bool Minimize = true>` で、`T` は 64 bit までの符号付き整数、`Minimize = false` で最大値を求めます。答えの型 `Answer` は `std::pair<__int128_t, int>` で、`{値, id}` です。問い合わせの返り値は `std::optional<Answer>` で、直線が 1 本もないときは `std::nullopt` を返します。

| 場面 | 使うもの | 計算量 |
| --- | --- | --- |
| 傾きを単調に追加し、$x$ は任意の順に問い合わせる | `query` | 追加は償却 $O(1)$、問い合わせは $O(\log n)$ |
| 傾きも $x$ も単調（典型的な DP） | `query_increasing` / `query_decreasing` | 追加も問い合わせも償却 $O(1)$ |
| 傾きが任意の順、または線分を追加する | [LiChaoTree](https://mkr33m.github.io/mkreem_library/DataStructure/LiChaoTree.hpp.html) | 直線の追加と問い合わせが $O(\log W)$（$W$ は定義域の大きさ） |

## 使用例

最小値で、傾きを減らしながら 3 本の直線を追加して問い合わせる例です。`__int128` は `std::cout` に直接出せないので、値が収まるなら `long long` に変換します。

```cpp
#include "DataStructure/ConvexHullTrick.hpp"
#include <iostream>

int main() {
    ConvexHullTrick<long long> cht;    // 最小値
    cht.add_line(3, 0);                // id 0: y = 3x
    cht.add_line(1, 4);                // id 1: y = x + 4
    cht.add_line(-2, 13);              // id 2: y = -2x + 13
    for (long long x : {0, 2, 3, 10}) {
        auto ans = cht.query(x);       // std::optional<std::pair<__int128, int>>
        std::cout << static_cast<long long>(ans->first) << ' ' << ans->second << '\n';
    }
    // 出力例
    // 0 0
    // 6 0
    // 7 1
    // -7 2
}
```

$x = 2$ では id 0 と id 1 がともに 6、$x = 3$ では id 1 と id 2 がともに 7 です。値が同じときは、小さい id が返ります。

DP の例です。AtCoder DP Z で、$dp_i = \min_{j<i}\bigl(dp_j + (h_i - h_j)^2\bigr) + C$ を、$h_i$ が増える順に `query_increasing` で解きます。直線は $y = -2h_j x + (dp_j + h_j^2)$ です。

```cpp
#include "DataStructure/ConvexHullTrick.hpp"
#include <iostream>

int main() {
    // 入力例
    // 5 6
    // 1 2 3 4 5
    int n;
    long long c;
    std::cin >> n >> c;
    ConvexHullTrick<long long> cht;    // 最小値、傾き -2h は減っていく
    long long dp = 0;
    for (int i = 0; i < n; ++i) {
        long long h;
        std::cin >> h;
        if (i) dp = static_cast<long long>(cht.query_increasing(h)->first) + h * h + c;
        cht.add_line(-2 * h, dp + h * h);
    }
    std::cout << dp << '\n';
    // 出力例
    // 20
}
```

最大値で、傾きを減らしながら追加し、$x$ を減らしながら `query_decreasing` で問い合わせる例です。

```cpp
#include "DataStructure/ConvexHullTrick.hpp"
#include <iostream>

int main() {
    ConvexHullTrick<long long, false> cht;   // 最大値
    cht.add_line(5, -40);                    // id 0: y = 5x - 40
    cht.add_line(2, -6);                     // id 1: y = 2x - 6
    cht.add_line(1, 0);                      // id 2: y = x
    for (long long x : {20, 10, 0}) {        // x は減らしながら問い合わせる
        auto ans = cht.query_decreasing(x);
        std::cout << static_cast<long long>(ans->first) << ' ' << ans->second << '\n';
    }
    // 出力例
    // 60 0
    // 14 1
    // 0 2
}
```

## API

```cpp
template<class T = long long, bool Minimize = true>
class ConvexHullTrick {
public:
    using Answer = std::pair<__int128_t, int>;   // {値, id}

    int add_line(T a, T b, int id = -1);
    std::optional<Answer> query(T x) const;
    std::optional<Answer> query_increasing(T x);
    std::optional<Answer> query_decreasing(T x);
    bool empty() const;
    int size() const;
    void clear();
};
```

| 操作 | 内容 | 計算量 |
| --- | --- | --- |
| `add_line(a, b, id)` | 直線 $y = ax + b$ を追加し、割り当てた id を返します。`id` を省略（`-1`）すると、追加した順に 0, 1, 2, … です。傾きの条件は下に書きます。 | 償却 $O(1)$ |
| `query(x)` | $x$ での最小値（`Minimize = false` なら最大値）と id を返します。$x$ は任意の順でかまいません。 | $O(\log n)$ |
| `query_increasing(x)` | `query` と同じ答えを返し、これ以降 $x$ が減らないものとして、不要になった直線を捨てます。 | 償却 $O(1)$ |
| `query_decreasing(x)` | 同様に、これ以降 $x$ が増えないものとして、不要になった直線を捨てます。 | 償却 $O(1)$ |
| `empty()` | 直線を 1 本も保持していなければ `true` です。 | $O(1)$ |
| `size()` | 保持している直線の本数です。不要な直線は取り除かれるので、追加した本数より少なくなることがあります。 | $O(1)$ |
| `clear()` | 直線をすべて消し、id の割り当ても 0 からに戻します。 | $O(n)$ |

## 傾きの条件

- 追加する傾きは、いま保持している直線の傾きの最小値以下か、最大値以上でなければなりません。両者の間（端は含まない）の傾きは `std::invalid_argument` を投げます。増加列にも減少列にも使え、傾きの範囲を両側に広げる順なら交互でもかまいません。
- 傾きが同じ直線は、切片が有利な方（最小なら $b$ が小さい方、最大なら大きい方）だけが残ります。切片も同じなら id が小さい方です。捨てられた直線にも id は割り当てられます。

```cpp
ConvexHullTrick<long long> cht;
cht.add_line(5, 0);
cht.add_line(1, 0);
cht.add_line(3, 0);   // 5 と 1 の間の傾きなので std::invalid_argument
```

## 問い合わせの条件

- `query_increasing` は $x$ が非減少の列、`query_decreasing` は非増加の列だけで使います。向きを混ぜたり、$x$ が逆戻りしたりすると、例外は出ずに、捨てた直線が必要になって誤った答えを返すことがあります。
- 捨てた直線は戻りません。`query_increasing` の後に `query` を呼ぶときも、$x$ はそれまでの問い合わせ以上にしてください。`query_decreasing` の後は、直前の問い合わせ以下にします。
- 傾きの追加順と問い合わせの向きは独立です。直線を追加する端と反対の端から捨てる組み合わせが標準で、最小値なら「傾きを減らして追加し、`query_increasing`」か「増やして追加し、`query_decreasing`」、最大値ならその逆の傾きの向きです。同じ端から追加と破棄をする組み合わせでも、答えは正しくなります。4 通りの組み合わせを、[tests/contest_bits_lines.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/contest_bits_lines.cpp) で全探索と比べて確認しています。
- 直線が 1 本もないとき `query*` は `std::nullopt` です。`->` で参照する前に `empty()` か戻り値を確認してください。

## 注意点

- **同値の id**: 最小値（最大値）を取る直線が複数あるときは、id が最も小さいものを返します。3 本の直線が 1 点で交わる場合、中央の直線は、id が両隣より小さいときだけ残します。
- **桁あふれ**: 値 $ax + b$ は `__int128` で計算します。`T` が `long long` でも、$a$、$b$、$x$ が全範囲を取りうる場合に桁あふれしません。交点の比較も割り算を使わず、128 bit の掛け算で厳密に行います。
- **型**: `T` は 64 bit までの符号付き整数で、`unsigned` や浮動小数点数を指定すると `static_assert` で止まります。答えの値は `__int128` なので、出力するときは `long long` に変換するか、自分で桁を出力します。
- **追加回数の上限**: `add_line` の呼び出しが（捨てられる直線も含めて）`INT_MAX` 回を超えると `std::length_error` を投げます。

## アルゴリズム

最小値なら下側の包絡線を、最大値なら上側の包絡線を、傾きの順に `std::deque` で持ちます。新しい直線は傾きの大きい端か小さい端に追加し、不要になった隣の直線を先に取り除きます。3 本の直線 $p, q, r$ のうち $q$ が不要かどうかは、交点の位置 $\dfrac{b_q - b_p}{a_p - a_q}$ と $\dfrac{b_r - b_q}{a_q - a_r}$ の大小で決まります。この比較は両辺に分母を掛け、符号と絶対値を分けて 128 bit の符号なし整数で行います。

`query` は、並んだ直線の隣同士を比べて、どちらが有利かが切り替わる位置を二分探索します。`query_increasing` は、$x$ が増えるにつれて最適な直線が先頭から後ろへ移ることを使い、先頭より次の直線が有利になったら先頭を捨てます。`query_decreasing` は末尾で同じことをします。直線は 1 本あたり 1 度しか追加も削除もされないので、償却 $O(1)$ です。

## 使われている問題

- [AtCoder DP Z - Frog 3](https://atcoder.jp/contests/dp/tasks/dp_z): [tests/verify/contest_bits_lines/dp_z.test.cpp](https://github.com/mkr33m/mkreem_library/blob/main/tests/verify/contest_bits_lines/dp_z.test.cpp)
