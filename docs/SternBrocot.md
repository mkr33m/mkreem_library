---
title: SternBrocot
documentation_of: //Math/SternBrocot.hpp
---

## 概要

正の有理数 $a/b$ を Stern–Brocot 木のノードとして扱います。次のことができます。

- 木の上の操作: 根からの経路（`encode`、`decode`）、深さ、祖先、最近共通祖先、部分木の範囲
- 分子・分母に上限があるときに $a/b$ を挟む 2 つの分数（`approximate`）
- 「小さい分数ほど真で、ある所から偽になる」単調な条件の境界の分数（`search`）

$T$ は `Fraction<T>` と同じ符号付き 32/64 bit 整数（`int`、`long long`）で、結果の分数は [Fraction](https://mkr33m.github.io/mkreem_library/Math/Fraction.hpp.html) で返ります。入力の $a, b$ は正の整数で、未約分でも構いません。C++17 以上と、`__int128_t` が使える GCC / Clang を想定しています。

### 分数のヘッダーの選び方

| やりたいこと | 使うもの |
| --- | --- |
| 四則演算、大小比較、切り捨て・切り上げ、`modint` への変換、連分数、小数・分数文字列の入出力。分母だけに上限があり、最も近い 1 つの分数がほしい（`limit_denominator`） | [Fraction](https://mkr33m.github.io/mkreem_library/Math/Fraction.hpp.html) |
| 分数の列を、約分も実数への変換もせずに大小順に並べる（`fraction_argsort`、`sort_fractions`）。負の分母や無限大も比較できる | [FractionCompare](https://mkr33m.github.io/mkreem_library/Math/FractionCompare.hpp.html) |
| 分子と分母の両方に上限があるときに $a/b$ を挟む分数、単調な条件の境界の分数、Stern–Brocot 木の経路・祖先・LCA | `SternBrocot`（このページ） |

`SternBrocot` の入力は正の分数だけです。負数や 0、無限大を入力する計算は `Fraction` を使ってください。

## 使用例

`main.cpp` として保存し、リポジトリのルートで `g++ -std=c++17 -I. main.cpp` のようにコンパイルします。コメントは出力です。`Fraction` の `<<` は、分母が 1 のとき分子だけを出力します（$3/1$ は `3`）。

```cpp
#include "Math/SternBrocot.hpp"
#include <iostream>

int main() {
    using S = SternBrocot<long long>;

    // 7/3 は根の 1/1 から右へ 2 回、左へ 2 回進んだ位置にある（圧縮経路 R2 L2）
    for (auto [dir, k] : S::encode(7, 3)) std::cout << dir << k << ' ';   // R2 L2
    std::cout << '\n';
    std::cout << S::decode({ {'R', 2}, {'L', 2} }) << '\n';   // 7/3
    std::cout << S::depth(7, 3) << '\n';                      // 4
    std::cout << *S::ancestor(7, 3, 2) << '\n';               // 3（深さ 2 の祖先は 3/1）
    std::cout << S::lca(7, 3, 8, 3) << '\n';                  // 5/2
    auto [lo, hi] = S::range(7, 3);                           // 7/3 の部分木は開区間 (2, 5/2)
    std::cout << lo << ' ' << hi << '\n';                     // 2 5/2

    // 分子・分母がともに 100 以下の分数のうち、355/113 を挟む最も狭い閉区間
    auto [x, y] = S::approximate(355, 113, 100);
    std::cout << x << ' ' << y << '\n';                       // 91/29 22/7
    // 範囲内に 355/113 自身があるときは、下側も上側もその分数（710/226 は約分すると 355/113）
    auto [u, v] = S::approximate(710, 226, 355);
    std::cout << u << ' ' << v << '\n';                       // 355/113 355/113

    // 分子・分母がともに 100 以下の分数で、n^2 <= 2 d^2 が真から偽に変わる境界（√2 を挟む）
    auto [lower, upper] = S::search(100, 100, [](long long n, long long d) {
        return n * n <= 2 * d * d;
    });
    std::cout << lower << ' ' << upper << '\n';               // 41/29 99/70
}
```

Library Checker の rational_approximation は、`approximate` をそのまま呼ぶだけです。

```cpp
int n, x, y;
std::cin >> n >> x >> y;
auto [l, r] = SternBrocot<int>::approximate(x, y, n);   // 分子・分母が n 以下で x/y を挟む
std::cout << l.num() << ' ' << l.den() << ' ' << r.num() << ' ' << r.den() << '\n';
```

`search` の条件で値を比べるときは、積が `T` を超えることがあるので広い型で計算します。次は、分子・分母が $p, q$ 以下の分数のうち $a/b$ 以下で最大のものと、$a/b$ より大きく最小のものです。

```cpp
auto [lo, hi] = SternBrocot<long long>::search(p, q, [&](long long n, long long d) {
    return __int128_t(n) * b <= __int128_t(d) * a;   // n/d <= a/b
});
```

## 早見表

`template<class T = long long> class SternBrocot` で、メンバー関数はすべて `static` です。`Path` は `std::vector<std::pair<char, T>>` で、圧縮経路を表します。以下の `F` は `Fraction<T>` です。

| 名前 | 戻り値 | 内容 |
| --- | --- | --- |
| `encode(a, b)` | `Path` | $a/b$ への圧縮経路。`{'R', k}` は右へ $k$ 回、`{'L', k}` は左へ $k$ 回進む。向きは交互で $k \ge 1$。根（1/1）は空の経路 |
| `encode(a, b, path)` | `void` | 同じ内容を `path` に書き込む。先に `clear()` し、容量を再利用する |
| `decode(path)` | `F` | 経路が指す分数。空の経路は 1/1。同じ向きが続いてもよい |
| `depth(a, b)` | `T` | 根からの辺の数（根の深さは 0）。経路の $k$ の総和 |
| `ancestor(a, b, d)` | `std::optional<F>` | 深さ $d$ の祖先。$d$ が `depth(a, b)` なら $a/b$ 自身。$d<0$ または深さより大きいと `std::nullopt` |
| `lca(a, b, c, d)` | `F` | $a/b$ と $c/d$ の最近共通祖先。一方が他方の祖先なら、その祖先 |
| `range(a, b)` | `std::pair<F, F>` | 部分木の境界 $(l, r)$。部分木の分数は、開区間 $(l, r)$ の正の有理数すべて。根は $(0/1, 1/0)$ |
| `approximate(a, b, p, q)` | `std::pair<F, F>` | 分子 $\le p$、分母 $\le q$ の分数で $a/b$ を挟む最も狭い閉区間 $[l, r]$ |
| `approximate(a, b, limit)` | `std::pair<F, F>` | 上限 $p$ と $q$ がどちらも `limit` の `approximate(a, b, limit, limit)` |
| `search(p, q, pred)` | `std::pair<F, F>` | 分子 $\le p$、分母 $\le q$ の分数のうち、`pred(分子, 分母)` が真の最大の分数と、偽の最小の分数 |

- 返る分数は常に既約で、分母は正です（無限大は $1/0$）。
- `a`、`b`、`c`、`d`、`p`、`q`、`limit` は 1 以上です。違反は `assert` で検査され、`NDEBUG` を定義すると検査されません。`ancestor` の `d` だけは例外で、根を表す 0 も指定でき、負のときは `std::nullopt` を返します。
- `a`、`b` などの引数は `T` の最大値まで渡せます（`long long` の最大値は `tests/stern_brocot.cpp` で調べています）。ただし `decode` は、結果が `T` に収まらないと例外を送出します。
- `approximate` と `search` では、境界の 0/1 と 1/0 も結果として返ることがあります。`pred` はこの 2 つに対しては呼ばれません。

## 注意

### 木と経路

- 根は 1/1 で深さ 0 です。ノードは中間分数 $\dfrac{l_n + r_n}{l_d + r_d}$ で、左の子は $(l, \text{ノード})$、右の子は $(\text{ノード}, r)$ を境界に持ちます。根の境界は $0/1$ と $1/0$ です。
- 0/1 と 1/0 は木のノードではなく、`range`、`approximate`、`search` の境界の値としてだけ現れます。それぞれ `Fraction<T>(0)` と `Fraction<T>::inf()` に等しく、無限大かどうかは `is_inf()` で判別できます。
- 入力が未約分なら、約分した分数と同じノードを指します。`encode(2, 4)` は `encode(1, 2)` と同じ `{'L', 1}` です。
- 経路は連分数と対応します。$a/b$ の連分数展開を $[a_0; a_1, \ldots, a_m]$（$m \ge 1$ なら $a_m \ge 2$）とすると、経路は $R^{a_0} L^{a_1} R^{a_2} \cdots$ の最後の項だけを 1 小さくしたものです（$355/113 = [3; 7, 16]$ は R3 L7 R15）。$a_0 = 0$ なら先頭の R は省かれます。
- `decode` は、`'L'` と `'R'` 以外の向きや $k \le 0$ で `std::invalid_argument` を送出します。指す分数の分子または分母が `T` の最大値を超えるときは、`std::overflow_error` です。`encode` が返す経路は常に復元できます。
- `ancestor` は例外を送出せず、存在しないときは `std::nullopt` を返します。`*` で取り出す前に確認してください。

### `approximate`

- 下側 $l$ は $a/b$ 以下で最大、上側 $r$ は $a/b$ 以上で最小の候補です。候補は分子 $\le p$、分母 $\le q$ の正の分数と、境界の 0/1、1/0 です。
- **$a/b$ を約分した分数が上限に収まるときは、$l = r = a/b$ です。** 収まらないときは $l < a/b < r$ で、$l$ と $r$ は隣接する分数（$l_n r_d - l_d r_n = -1$）です。
- 境界の 0/1 と 1/0 を除くと、最小の正の有限な候補は $1/q$、最大の正の有限な候補は $p/1$ です。$a/b$ が $1/q$ より小さいと $l$ は 0、$p/1$ より大きいと $r$ は $1/0$ になります。たとえば `approximate(1, 5, 3)` は `0` と `1/3`、`approximate(5, 1, 3)` は `3` と `1/0` です。
- 上限が分母だけで、最も近い 1 つの分数がほしいときは、`Fraction` の `limit_denominator` を使います。

### `search`

- `pred(n, d)` は、$1 \le n \le p$、$1 \le d \le q$ の既約な $(n, d)$ に対して呼ばれ、`bool` に変換できる値を返します。最初に `pred(1, 1)` が呼ばれます。
- **単調である必要があります。** 分数が小さいほど真で、2 つの既約分数 $a/b < c/d$ について、`pred(c, d)` が真なら `pred(a, b)` も真でなければなりません（ここでの $a, b, c, d$ は `pred` の引数の例で、上の入力とは別です）。常に真、常に偽でも構いません。単調でないときの結果は保証されず、例外も送出されません。
- 戻り値 $(l, r)$ の $l$ は `pred` が真の最大の分数、$r$ は偽の最小の分数で、必ず $l < r$ です。真の候補がなければ $l = 0$、偽の候補がなければ $r = 1/0$ になります。たとえば常に真なら $l = p/1$、常に偽なら $r = 1/q$ です。
- `approximate(a, b, p, q)` は、`pred(n, d)` を $n/d \le a/b$ とした `search(p, q, pred)` と下側が一致します。上側は、$a/b$ が範囲内に収まるとき、`approximate` が $a/b$ 自身、`search` が $a/b$ より大きい最小の分数になる点だけが異なります。$a/b$ が決まっているなら、`pred` が要らない `approximate` を使います。
- `pred` の中の計算が `T` に収まるか確認してください。引数の $n, d$ は $p, q$ 以下ですが、`n * b` のような積は溢れることがあります。

## 計算量

| 操作 | 時間 | 追加メモリ |
| --- | --- | --- |
| `encode`、`depth`、`ancestor`、`lca`、`range`、`approximate` | $O(\log \max(a, b))$ | $O(1)$（`encode` の出力を除く） |
| `decode` | $O(\text{経路の要素数})$ | $O(1)$ |
| `search` | `pred` の呼び出しが $O(\log \max(p, q))$ 回で、ほかの計算は 1 回につき $O(1)$ | $O(1)$ |

経路の要素数は $O(\log \max(a, b))$ です。深さが $10^{18}$ に近くても、同じ向きの連続を 1 回で進めるので、辺を 1 本ずつたどりません。

## アルゴリズム

### 木と圧縮経路

ノードは、隣接する既約分数の組 $(l, r)$ の中間分数です。隣接とは $l_n r_d - l_d r_n = -1$ のことで、中間分数と各境界も隣接するので、すべてのノードは既約で、異なるノードは異なる値になります。根の組は $(0/1, 1/0)$ です。

$a/b$ への道は、引き算で行うユークリッドの互除法と同じです。

- $a > b$ なら右へ進み、$a \leftarrow a - b$
- $a < b$ なら左へ進み、$b \leftarrow b - a$
- $a = b$ で到着

同じ向きの連続は割り算でまとめます。$a > b$ のとき、右へ進む回数は $\lceil a/b \rceil - 1$ です。この回数分の移動は、$l$ を $l + k r$（成分ごとの加算）に更新する 1 回の操作で済みます。`ancestor` は残りの深さまでで連続を打ち切り、`lca` は 2 つの分数の経路を同時にたどって、向きか回数が食い違う所で止まります。

### approximate

$a/b$ への経路を、境界を更新しながら進みます。次の連続を最後まで進めると上限（分子が $p$、分母が $q$）を超える場合は、そこで進める最大回数 $\min\left(\left\lfloor \dfrac{p - u_n}{v_n} \right\rfloor, \left\lfloor \dfrac{q - u_d}{v_d} \right\rfloor\right)$ だけ進めて止めます。$u$ は更新する側の境界、$v$ は反対側の境界で、$v_n$ または $v_d$ が 0 のときはその項を無視します。木を下に進むと、ノードの分子と分母はそれぞれ非減少で、少なくとも一方は増えます。そのため、超えたノードの子孫はすべて範囲外であり、そのときの境界が答えです。最後まで進めても、$a/b$ が範囲内ならそれ自身を返します。

### search

最初に `pred(1, 1)` で進む向きを決めます。各向きの連続移動数を、倍々に増やして行き過ぎるまで調べ（指数探索）、半分ずつ戻して最大の移動数を決めます（二分探索）。上限 $p, q$ を超える移動は `pred` を呼ばずに打ち切ります。次のノードは反対側と判定済みなので、向きを反転して続けます。上限で進めなくなったら、そのときの境界を返します。

## 検証

- `tests/stern_brocot.cpp`: `int` で $a, b \le 30$ のすべてについて、1 辺ずつ進む実装と `encode`、`decode`、`depth`、`ancestor`、`range` を照合し、$c, d \le 10$ との `lca` も調べます。$a, b \le 19$、$p, q \le 11$ では、候補の分数を全列挙した結果と `approximate`、`search` を照合します。`long long` の最大値 $m$ について、`depth(1, m)`、`ancestor(m, 1, m - 2)`、`decode` の例外（`std::overflow_error` と `std::invalid_argument`）、`approximate` と `search` の端の値を調べ、乱数 10000 組で `decode(encode(a, b))` と、`approximate` と `search` の一致を確かめます。
- `tests/verify/fraction/stern_brocot.test.cpp`（[Library Checker: Stern-Brocot Tree](https://judge.yosupo.jp/problem/stern_brocot_tree)）: `SternBrocot<int>` の `encode`、`decode`、`lca`、`ancestor`、`range` を使います。`encode` は `Path` を再利用します。
- `tests/verify/fraction/rational_approximation.test.cpp`（[Library Checker: Rational Approximation](https://judge.yosupo.jp/problem/rational_approximation)）: `approximate(x, y, n)` の下側と上側をそのまま出力します。
