---
title: FractionCompare
documentation_of: //Math/FractionCompare.hpp
---

## 概要

分数 $a/b$ を約分せず、(分子, 分母) の組のまま比べたり並べ替えたりします。`std::pair` の列に加えて、`Fraction<T>` の列もそのまま扱えます。`#include "Math/FractionCompare.hpp"` で使えます。`Fraction` を渡すときは `Math/Fraction.hpp` も include します（`Math/Fraction.hpp` だけでも足ります）。C++17 以降が必要で、GCC / Clang の `__int128` を使います。

浮動小数点は使いません。分子・分母が符号付き 64 bit いっぱいでも、分母が負でも、分母 $0$（$\pm\infty$）が混ざっていても、誤差なく比べられます。

どのライブラリを使うかは次の表で選びます。

| やりたいこと | 使うもの |
| --- | --- |
| 分数の四則演算を厳密に行う。既約分数として持つ。`floor` などの丸め、有限小数の読み取り、連分数、分母の上限つきで最も近い分数 | [Fraction](https://mkr33m.github.io/mkreem_library/Math/Fraction.hpp.html) |
| (分子, 分母) の組を、約分せずに比べる・並べ替える・`std::set` のキーにする。`Fraction` の列を、変換せずに並べ替える | このページ（FractionCompare） |
| 分子・分母に上限をつけた近似、単調な条件の境界の探索 | [SternBrocot](https://mkr33m.github.io/mkreem_library/Math/SternBrocot.hpp.html) |

`Math/Fraction.hpp` はこのヘッダーを include するので、Fraction を使うコードでも同じ関数が使えます。`Fraction` は構築のたびに約分し、既約・正の分母で表せない値（たとえば `Fraction<long long>(1, LLONG_MIN)`）は `std::overflow_error` になります。値を保持せず並べるだけなら、約分しないこのページの `std::pair` 向けの関数を使えば、この制限を受けません。すでに `std::vector<Fraction<T>>` を持っているなら、`pair` の列に変換したり再約分したりせず、そのまま `fraction_argsort`、`sort_fractions` に渡せます。

| 目的 | 使うもの |
| --- | --- |
| 整数 4 つで表した 2 つの分数を 1 回比べる | `compare_fraction`（3 値）、`fraction_less`（真偽） |
| `std::sort`、`std::set`、`std::map` などの比較関数 | `FractionLess`。`set` / `map` ではキー型を `pair` か `Fraction` のどちらかに決める。`pair` と `Fraction` の混在は、`FractionLess` を直接呼ぶ場合だけ |
| 並べ替え後の元の添字が欲しい。同値は入力順に保ちたい | `fraction_argsort` |
| 組または `Fraction` そのものを並べ替えたい。同値は入力順に保ちたい | `sort_fractions` |

`Fraction` どうしなら、`std::sort(v.begin(), v.end())` のように `<` でも並べ替えられます。ただし `std::sort` は安定ではありません。添字が欲しいときや、同値を入力順に保ちたいときは `fraction_argsort`、`sort_fractions` を使います。

## 使用例

### 並べ替えと添字

`(分子, 分母)` の列を昇順・降順の添字にします。同値の分数は、降順でも入力順です。`sort_fractions` は組を変更せず並べ替えるだけで、約分も符号の正規化もしません。

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Math/FractionCompare.hpp"

int main() {
    using P = std::pair<long long, long long>;
    // 値: 1/2, -1/2, 1/2, -1/2, +∞, 0
    std::vector<P> v = { {3, 6}, {-1, 2}, {1, 2}, {2, -4}, {5, 0}, {0, 7} };

    assert((fraction_argsort(v) == std::vector<int>{1, 3, 5, 0, 2, 4}));
    assert((fraction_argsort(v, true) == std::vector<int>{4, 0, 2, 5, 1, 3}));

    sort_fractions(v);
    assert((v == std::vector<P>{ {-1, 2}, {2, -4}, {0, 7}, {3, 6}, {1, 2}, {5, 0} }));
}
```

### Fraction の列

`std::vector<Fraction<>>` をそのまま渡せます。`Fraction<>` は `Fraction<long long>` です。`fraction_argsort` は `v` を変更せず、添字（0 始まり）を返します。`sort_fractions` は `v` 自体を並べ替えます。降順でも、同値は入力順です。

```cpp
#include <cassert>
#include <vector>
#include "Math/Fraction.hpp"

int main() {
    std::vector<Fraction<>> v{ {2, 3}, {1, 2}, {2, 4} };  // 2/3, 1/2, 1/2（2/4 は約分される）

    auto p = fraction_argsort(v);
    assert((p == std::vector<int>{1, 2, 0}));  // v は変わらない
    assert(v[0] == Fraction<>(2, 3));

    assert((fraction_argsort(v, true) == std::vector<int>{0, 1, 2}));  // 同値の 1, 2 は入力順

    sort_fractions(v, true);  // 降順: 2/3, 1/2, 1/2
    assert(v[0] == Fraction<>(2, 3) && v[1] == Fraction<>(1, 2) && v[2] == Fraction<>(1, 2));
}
```

### 比較と FractionLess

`LLONG_MIN` や負の分母、分母 $0$ も扱えます。`FractionLess` は `std::pair` と `Fraction` の比較関数で、等しい値は同じキーになります。

```cpp
#include <cassert>
#include <climits>
#include <set>
#include <utility>
#include "Math/FractionCompare.hpp"

int main() {
    assert(fraction_less(1, 3, 1, 2));                           // 1/3 < 1/2
    assert(compare_fraction(2, 4, -1, -2) == 0);                 // 1/2 と 1/2
    assert(compare_fraction(1, -3, 0, 1) == -1);                 // -1/3 < 0
    assert(compare_fraction(LLONG_MIN, -1, LLONG_MAX, 1) == 1);  // 2^63 > 2^63 - 1
    assert(compare_fraction(-7, 0, LLONG_MIN, 1) == -1);         // -∞ は有限値より小さい

    std::set<std::pair<int, int>, FractionLess> s;
    s.emplace(1, 2);
    s.emplace(2, 4);    // 1/2 と同値なので入らない
    s.emplace(-1, -2);  // 同上
    s.emplace(1, 3);
    assert(s.size() == 2);
    assert(*s.begin() == std::make_pair(1, 3));
}
```

`FractionLess{}` は `pair` と `Fraction` を混ぜて比べることもできます。左右どちらが `Fraction` でもよく、`Fraction<int>` と `Fraction<long long>` のように幅が違ってもかまいません。

```cpp
#include <cassert>
#include <utility>
#include "Math/Fraction.hpp"

int main() {
    FractionLess less;
    assert(less(Fraction<int>(1, 3), Fraction<long long>(1, 2)));                       // Fraction どうし（幅が違う）
    assert(less(Fraction<>(1, 3), std::pair<int, int>(2, 4)));                          // Fraction と pair
    assert(!less(std::pair<long long, long long>(2, 4), Fraction<int>(1, 2)));          // pair と Fraction。等しい
    assert(less(std::pair<int, int>(-5, 0), Fraction<>::inf()));                        // -∞ < +∞
}
```

### ABC308 C: 成功率の降順

各人の成功数 $A_i$、失敗数 $B_i$ から、成功率 $A_i/(A_i+B_i)$ の降順に番号を並べます。同じ率は番号の小さい順で、`fraction_argsort(rates, true)` の結果と一致します。`tests/verify/fraction/abc308_c.test.cpp` と同じ方法です。

```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "Math/FractionCompare.hpp"

int main() {
    int n;
    std::cin >> n;
    std::vector<std::pair<int, int>> rates(n);
    for (auto& [a, b] : rates) {
        std::cin >> a >> b;
        b += a;  // 分母は試行回数 A + B
    }
    auto order = fraction_argsort(rates, true);
    for (int i = 0; i < n; ++i) std::cout << order[i] + 1 << (i + 1 == n ? '\n' : ' ');
}
```

入力:

```text
3
1 3
3 1
2 2
```

出力（率は 1/4、3/4、1/2 なので、3/4、1/2、1/4 の順）:

```text
2 3 1
```

## API 早見表

| 名前 | 戻り値 | 内容 |
| --- | --- | --- |
| `compare_fraction(a, b, c, d)` | `int` | $a/b$ と $c/d$ を比べる。前者が小さければ $-1$、等しければ $0$、大きければ $1$ |
| `fraction_less(a, b, c, d)` | `bool` | $a/b < c/d$ なら真 |
| `FractionLess{}(x, y)` | `bool` | 分数として `x` が `y` より小さければ真（`pair` の辞書順比較ではない）。`x`、`y` は `std::pair<A, B>` と `Fraction<T>` のどちらでもよく、4 通りの組み合わせすべてを受け付ける。同じ型の `Fraction` どうしはその `operator<` を使う。それ以外（型の違う `Fraction` どうし、`pair` を含む組）は、分子・分母（`pair` は `first`、`second`、`Fraction` は `num()`、`den()`）を `fraction_less` に渡して比べる |
| `fraction_argsort(values, descending = false)` | `std::vector<int>` | 整列後の `k` 番目の元の添字（0-indexed）を `order[k]` に入れて返す。`values` は変更しない |
| `sort_fractions(values, descending = false)` | `void` | `values` を並べ替える。分子・分母は変更しない |

- `compare_fraction`、`fraction_less`、`FractionLess` は `constexpr` です。`static_assert` にも使えます。
- `compare_fraction`、`fraction_less` の引数は、従来どおり整数 4 つ `(a, b, c, d)` です。`Fraction` や `pair` は渡せません。
- `A`、`B`、`C`、`D` は、符号付き整数で幅が 64 bit 以下なら、互いに違う型でもかまいません。符号なし整数や `__int128` はコンパイルエラーです。
- `FractionLess` の `pair` の要素型も同じ条件です。`Fraction<T>` の `T` は符号付き 32 bit または 64 bit（既定は `long long`）で、`Fraction<int>` と `Fraction<long long>` の混在も比べられます。`Fraction` の定義は `Math/Fraction.hpp` にあります。
- `fraction_argsort` と `sort_fractions` の引数は、次のどちらかです。`T` は上と同じ条件で、`pair` の分子と分母は同じ型です。`descending` が真なら降順です。
  - `std::vector<std::pair<T, T>>`
  - `std::vector<Fraction<T>, Alloc>`（アロケータ `Alloc` も推論される）

## 仕様

### 分数の値

`(a, b)` は次の値を表します。

| 入力 | 値 |
| --- | --- |
| $b \ne 0$ | 有理数 $a/b$。$b<0$ でもよく、$a=0$ なら $0$ |
| $b=0$、$a>0$ | $+\infty$ |
| $b=0$、$a<0$ | $-\infty$ |
| $a=b=0$ | 不定形。`std::domain_error` |

- 分母 $0$ では分子の符号だけを使います。`5/0` と `1/0` は同じ $+\infty$ で、同符号の無限大は等しいと判定します。
- 無限大は、すべての有限値より大きい（または小さい）です。
- 約分前でも比較できます。`3/6`、`-1/-2`、`1/2` はすべて等しいです。

### 範囲

有限値どうしの比較では、交差積 $a\cdot d$ と $c\cdot b$ を符号付きの倍幅整数で作って比べます。引数がすべて 32 bit 以下なら 64 bit、それ以外なら 128 bit です。各積の絶対値は $2^{126}$ 以下なので、最小値を含む符号付き 64 bit の全域でオーバーフローしません。分母の符号が異なるときは不等号の向きを反転します。最小値の符号反転はしません。

### 並べ替えの順序

- 昇順・降順のどちらでも、同値の要素は入力順（添字が小さい方が先）です。降順の結果は、昇順の結果を単に逆順にしたものではありません。
- `sort_fractions` は `fraction_argsort` で並べ替えの順序を決めてから、要素をその順に並べ直します。分子・分母は変更しません。
- 空列では、`fraction_argsort` は空の添字列を返し、`sort_fractions` 後も `values` の要素数は 0 のままです。要素 1 つの列も、$0/0$ を除き、値と順序は変わりません。$0/0$ なら `std::domain_error` です。
- ただし `sort_fractions` は、結果を一時ベクタに作って `values` と `swap` します。空列や要素 1 つの列でも、元の要素への参照・ポインタ・イテレータは保持されません。値と順序が変わらないことと、参照が有効であり続けることは別です。

### FractionLess

`FractionLess` に `is_transparent` はないので、異種キーでの `find` などには対応していません。`std::set` や `std::map` はキー型を決めて使います。

`FractionLess` は `fraction_less` と同じ狭義弱順序です。**同値な分数を区別しません**。`std::set<std::pair<int, int>, FractionLess>` や `std::map` では、`1/2` と `2/4` は同じキーです。1 つ目を残して 2 つ目は入りません。`Fraction` は常に約分されているので、`Fraction` どうしなら同値な値は完全に同一です。

`std::sort(v.begin(), v.end(), FractionLess{})` は安定ではなく、同値な要素の順序は不定です。同値の順序を保ちたいときは `std::stable_sort` か、`fraction_argsort`、`sort_fractions` を使います。

### 例外

| 例外 | 条件 |
| --- | --- |
| `std::domain_error` | `compare_fraction`、`fraction_less`、`FractionLess` が $0/0$ を比べた。`fraction_argsort`、`sort_fractions` の `pair` の列に $0/0$ が含まれる（要素数が `INT_MAX` 以下の範囲では、1 要素でも例外。先に要素数の上限超過の `std::length_error` を判定する） |
| `std::length_error` | `fraction_argsort`、`sort_fractions` の要素数が `int` の最大値を超える |

`sort_fractions` は、並べ替えの順序を決める段階で例外が出たとき、`values` を変更しません。

`Fraction` は $0/0$ を表せない（構築時に `std::domain_error`）ので、`Fraction` の列と、`Fraction` どうしの `FractionLess` では、この例外は起きません。`pair` との混在では、`pair` 側が $0/0$ なら起きます。

## 計算量

$n$ を要素数とします。

| 操作 | 時間 | 追加領域 |
| --- | --- | --- |
| `compare_fraction`、`fraction_less`、`FractionLess` | $O(1)$ | $O(1)$ |
| `fraction_argsort`、`sort_fractions` | 最悪 $O(n \log n)$ | $O(n)$ |

`fraction_argsort` の実装は、要素数で場合分けします。

- **$n<256$**: 添字を `std::sort` で並べます。比較は交差積に、同値なら添字の小さい方を先にする規則を加えたものです。
- **$n \ge 256$**: 各要素を 22 bit の整数キーにして、11 bit ずつ 2 回の安定な基数ソートで並べます。同じキーが連続する区間だけ、整列済みか確かめて、未整列なら `std::sort` で並べます。比較は上と同じです。キーが異なる要素どうしはキーの大小で決まるので、比較用の交差積は不要です。

キーは次のように作ります。有限な $a/b$ に対し $k=\lfloor 2^{21}\lvert a\rvert/(\lvert a\rvert+\lvert b\rvert)\rfloor$ とします。$\lvert a\rvert/(\lvert a\rvert+\lvert b\rvert)$ は $\lvert a/b\rvert$ に対して単調に増えるので、値が負ならキーを $2^{21}-k$、そうでなければ $2^{21}+k$ とします。$-\infty$ は $0$、$+\infty$ は $2^{22}-1$ です。キーは値に対して単調（非減少）なので、キーが違えば大小は決まり、同じキーの要素だけ正確に比べれば順序は正しく決まります。降順ではキーのビットを反転します。

先頭 16 要素が同じキーになり、先頭の要素 $u/v$ が有限なら、全要素のキーを作り直します。各要素 $a/b$ と基準値 $u/v$ の差に $\lvert v\rvert$ を掛けた大きさ $\lvert av-bu\rvert/\lvert b\rvert$ の指数部と上位 13 bit の仮数をキーに使います。符号は元の差 $a/b-u/v$ の符号です。$\lvert v\rvert$ は全要素で共通なので、順序は変わりません。値が狭い範囲に集中していても、キーが散らばるようにするためです。分母 $0$ の要素は、元のキーのままです。

同じキーに入る要素が少なければ、全体はほぼ $O(n)$ です。多数の異なる値が同じキーに入ると、その区間が $O(m \log m)$（$m$ は区間の要素数）になり、最悪では全体が $O(n \log n)$ です。実装上の追加領域は、$n \ge 256$ のとき、添字 $n$ 個と、キーと添字の組の配列 2 本（各 $8n$ バイト）、2048 要素のカウント 2 本です。`sort_fractions` は並べ直した複製も一時的に持ちます。

## 注意点

- `fraction_argsort`、`sort_fractions` が受け取るのは、分子と分母が同じ型 `T` の `std::vector<std::pair<T, T>>` と、`std::vector<Fraction<T>, Alloc>` だけです。`std::pair<int, long long>` や `std::tuple` の列、`std::array`、`Fraction` と `pair` が混ざった列は渡せません。そのような列には `FractionLess`（`pair` と `Fraction`）や、`fraction_less(a[i], b[i], a[j], b[j])` を使う比較関数で `std::sort` します。後者は同値の順序が不定です。
- `std::vector<Fraction<T>>` は、`pair` の列に直したり、再約分したりする必要はありません。`fraction_argsort`、`sort_fractions` は、必要な要素の `num()`、`den()` を読むだけです。
- `fraction_argsort<int>({ {2, 3}, {1, 2} })` のように波括弧で直接渡す呼び出しは、従来どおり `pair` 版になります。
- 符号なし整数（`size_t` など）の列は、`long long` に詰め替えてから使います。詰め替えてよいのは、すべての値が `LLONG_MAX` 以下のときだけです。
- 比較そのものはオーバーフローしませんが、分子・分母を `b += a` のように自分で計算して作る場合、和が型の範囲に収まることは呼び出し側で確かめます。`Fraction` を作る場合は、構築時の約分や範囲の検査も受けます。
- `pair` の列だけを扱うなら、`Math/FractionCompare.hpp` だけで従来どおり使えます。`Fraction` を渡すには `Math/Fraction.hpp` が必要です。
- `Fraction` どうしの昇順だけなら `<` で `std::sort` することもできます。同値の順序を保つ必要があるときや添字が欲しいときは、このページの関数を使います。
- 添字は `int` で 0-indexed です。

## Verify

- [`tests/verify/fraction/abc308_c.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/fraction/abc308_c.test.cpp.html): [AtCoder ABC308 C](https://atcoder.jp/contests/abc308/tasks/abc308_c)。成功率 $A_i/(A_i+B_i)$ を `std::pair<int, int>` で持ち、`fraction_argsort(rates, true)` で降順の番号を求めます。同率は番号の小さい順という問題の規則と、降順でも同値は入力順という仕様が一致します。
- [`tests/verify/fraction/sort_points_by_argument.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/fraction/sort_points_by_argument.test.cpp.html): [Library Checker Sort Points by Argument](https://judge.yosupo.jp/problem/sort_points_by_argument)。点を $y<0$ と $y \ge 0$ の 2 つの半平面に分けます。各半平面で $-x/y$ は偏角に対して単調に増えるので、これを `Fraction<int>` のキーにして、`std::vector<Fraction<int>>` のまま `fraction_argsort` で添字を求め、点を並べます。原点は正の $x$ 軸と同じ偏角として扱うので、キーを $-\infty$（`Fraction<int>(-1, 0)`）にします。`pair` の列に変換せずに `Fraction` の列を渡す使い方の確認です。

回帰テスト `tests/fraction.cpp` は、`int` と `long long` について次を確かめます。

- 最小値、最小値 + 1、$-2$、$-1$、$0$、$1$、$2$、最大値 $-1$、最大値から作った (分子, 分母)（$0/0$ を除く）の全ての組み合わせで、3 つの比較関数が 128 bit の基準実装と一致する。
- 2 のべき乗を含む組、乱択の 50000 要素、先頭 16 要素が同一で後ろに極値や無限大を含む列、値が $1$ 付近に集中した 80000 要素について、`fraction_argsort` と `sort_fractions` の昇順・降順の結果が、基準の比較による `std::stable_sort` の結果と一致する。
- `std::vector<Fraction<T>>` について、空列、$+\infty$ だけの列、極値・無限大・同値の分数を含む 255、256、257 要素の列、先頭 16 要素が同一で後ろに極値を含む列で、昇順・降順の `fraction_argsort` と `sort_fractions` の結果が、`<` による `std::stable_sort` の結果と一致する。`FractionLess{}` での `std::sort` 後の列が整列済みで、`sort_fractions` で逆順から元に戻せることも確かめる。
- $0/0$ を含む列と、$0/0$ だけの列で `std::domain_error` になる。`compare_fraction(0, 0, 1, 2)` と `fraction_less(1, 2, 0, 0)` も同様。`FractionLess{}` に `Fraction` と $0/0$ の `pair` を渡した場合も同様。
- `compare_fraction(LLONG_MIN, -1, LLONG_MAX, 1) == 1` と `fraction_less(1, -3, 0, 1)` を `static_assert` で確かめる。`FractionLess{}` についても、`Fraction<int>` と `Fraction<long long>`、`Fraction` と `pair`、無限大どうしを `static_assert` で確かめる。

CI の `.github/ci/regression/fraction.sh` は、このテストを `g++ -std=c++17`（AddressSanitizer と UndefinedBehaviorSanitizer 付き）と `clang++ -std=c++20` でビルドして実行します。
