---
title: SparseFPSExp
documentation_of: //Math/SparseFPSExp.hpp
---

## 概要

項数の少ない形式的冪級数（FPS）$f$ から $\exp(f) \bmod x^n$ を求めます。使う関数は `sparse_fps_exp(n, terms)` だけです。$g=\exp(f)$ が $g^{\prime}=f^{\prime}g$ を満たすことを使い、係数を低い次数から 1 つずつ決めます。畳み込みは使いません。有効な項が $k$ 個なら $O(nk)$ で、$k$ が小さいときに向きます。

```cpp
template<class Mint>
std::vector<Mint> sparse_fps_exp(int n, const std::vector<std::pair<int, Mint>>& terms);
```

| 引数・戻り値 | 意味 |
| --- | --- |
| `n` | 求める長さ。$0\le n\le M$（$M$ は法） |
| `terms` | $f=\sum_j f_jx^j$ の項 `(j, f_j)` の配列。次数 $j$ は正で狭義昇順 |
| 戻り値 | 長さ `n` の配列。`g[i]` が $x^i$ の係数。$n\ge1$ なら `g[0] == 1` |

`#include "Math/SparseFPSExp.hpp"` だけで使えます（`Math/ModInt.hpp` も読み込まれます）。`all_includes.hpp` にも含まれます。`Mint` には [Math/ModInt.hpp](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) の `StaticModInt`・`DynamicModInt` を渡します。ACL の `modint` も渡せますが、AVX2 の経路（後述）は使われません。次数は正に限るので、表せるのは定数項が 0 の $f$ だけです。

## 使用例

Library Checker と同じ形式の入力です。1 行目が `n k`、続く `k` 行が各項の `次数 係数` です。

```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "Math/SparseFPSExp.hpp"

int main() {
    using mint = ModInt998244353;
    int n, k;
    std::cin >> n >> k;
    std::vector<std::pair<int, mint>> terms(k);
    for (auto& [j, c] : terms) std::cin >> j >> c;  // 次数は正で狭義昇順
    const std::vector<mint> g = sparse_fps_exp(n, terms);
    for (int i = 0; i < n; ++i) std::cout << g[i] << (i + 1 < n ? ' ' : '\n');
}
```

$f=x+x^3$ の $\exp(f) \bmod x^5$ です。

```
5 2
1 1
3 1
```

出力は次のとおりです。$1,\ 1,\ \tfrac12,\ \tfrac76,\ \tfrac{25}{24}$ を法 $998244353$ で表した値です。

```
1 1 499122177 166374060 291154604
```

次数の圧縮、無視される項、空の結果、例外の例です。入力はありません。

```cpp
#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>
#include "Math/SparseFPSExp.hpp"

using mint = ModInt998244353;
using Terms = std::vector<std::pair<int, mint>>;

void show(const std::vector<mint>& g) {
    for (std::size_t i = 0; i < g.size(); ++i)
        std::cout << g[i] << (i + 1 < g.size() ? ' ' : '\n');
}

int main() {
    // exp(x^2) mod x^6 = 1 + x^2 + x^4 / 2。次数の最大公約数 2 で圧縮して求める。
    const auto a = sparse_fps_exp(6, Terms{ {2, 1} });
    assert(a.size() == 6 && a[2] == 1 && a[4] == mint(1) / 2 && a[5] == 0);
    show(a);

    // 次数 1 の項は係数が 0、次数 9 の項は n 以上なので無視される。
    // 残りは 2 x^3 なので exp(2 x^3) mod x^8 = 1 + 2 x^3 + 2 x^6。
    const auto b = sparse_fps_exp(8, Terms{ {1, 0}, {3, 2}, {9, 5} });
    assert(b.size() == 8 && b[3] == 2 && b[6] == 2);
    show(b);

    // n = 0 は空。有効な項がなければ 1, 0, 0, ... になる。
    assert(sparse_fps_exp(0, Terms{}).empty());
    const auto c = sparse_fps_exp(3, Terms{});
    assert(c[0] == 1 && c[1] == 0 && c[2] == 0);

    // 次数が狭義昇順でなければ std::invalid_argument。
    try {
        sparse_fps_exp(4, Terms{ {2, 1}, {1, 1} });
    } catch (const std::invalid_argument&) {
        std::cout << "invalid_argument\n";
    }
}
```

出力は次のとおりです。

```
1 0 1 0 499122177 0
1 0 0 2 0 0 2 0
invalid_argument
```

`terms` に波括弧の初期化子を直接渡すと `Mint` を推論できません。`sparse_fps_exp<mint>(n, { {1, 2} })` のようにテンプレート引数を書くか、上のように `Terms{ ... }` を作って渡します。

## 入力の条件と例外

法 $M$ は素数でなければなりません。素数かどうかは検査せず、素数でない法の結果は保証しません。動的な法は呼ぶ前に `set_mod` で決め、呼び出し中に変えないでください。$n\le M$ は、係数の計算で割る $i$（$1\le i<n$）が法と互いに素になる条件です。

| 入力 | 扱い |
| --- | --- |
| `n < 0` または `n > Mint::mod()` | `std::invalid_argument`（`"invalid series length"`） |
| 次数が 0 以下、または直前の次数以下（重複を含む） | `std::invalid_argument`（`"degrees must be positive and increasing"`）。後ろの項まで、`n` 以上の次数や係数 0 の項も含めて全項を検査する。`n = 0` でも検査する |
| 次数が `n` 以上の項、係数が 0 の項 | 結果に影響しないので無視する（順序は検査される） |
| `n = 0` | 空の配列 |
| 有効な項がない（`terms` が空、または全項が無視される） | $1,0,0,\dots$（長さ `n`） |

- `terms` の係数は $f$ の係数 $f_j$ です。$jf_j$ ではありません。
- 同じ次数の項が複数あると例外です。呼び出し側で係数を合算し、次数順に並べてから渡してください。

## 計算量

次の記号を使います。

- $t$: `terms.size()`
- $k$: 有効な項の数（次数が $n$ 未満で係数が 0 でない項）
- $s$: 有効な項の次数の最大公約数
- $m=\lceil n/s\rceil$: 圧縮後の長さ（$k=0$ のとき $m=n$）

| 経路 | 時間 | 空間 |
| --- | --- | --- |
| 最悪（スカラーの通常経路） | $O(t\log n+n+mk)$ | $O(n)$ |
| AVX2 | $O(t\log n+n)$ | $O(n)$ |

- 時間は `Mint` の演算回数です。$t\log n$ は入力の検査と最大公約数の分で、通常は無視できます。
- 逆元は 4096 要素ごとに `batch_inv` で 1 回だけ求めるので、$O(\lceil m/4096\rceil\log M)$ で、$m$ に比べて無視できます。
- AVX2 の経路が選ばれるのは $k\le16$ のときだけなので、$mk=O(n)$ です。$k\le16$ ならスカラーの経路も同じ上界で、違いは定数倍だけです。
- 空間は結果を含めた量です。結果のほかに、有効な項の配列 $O(k)$ と 4096 要素分のブロックの作業領域を持ちます。上の非零位置の添字列も補助領域で、最大 $O(m)$ です。$k<n$ なので全体で $O(n)$ です。$s>1$ のときは、圧縮した結果（$m$ 要素）と、展開した結果（$n$ 要素）が同時に存在します。

## 実装の経路

有効な項を選んで次数を圧縮した後、条件が揃えば AVX2 の経路、そうでなければスカラーの経路で解きます。どちらも結果は同じです。

### スカラーの経路（通常経路）

位置 $i$ ごとに、次数が $i$ 以下の有効な項の $jf_j\,g_{i-j}$ を足し、$i$ で割ります。$1/i$ は 4096 位置ごとに `batch_inv` でまとめて求めます。

- 位置で使う項が 16 個以下（法が $2^{30}$ より大きければ 4 個以下）のときは、最小次数の項（直近の係数への依存）を分けて扱います。それ以外の項の積を 64 bit 整数に足し込んで剰余を 1 回取り、直近の項の積は別に足します。剰余を最後に 1 回だけ取るわけではありません。
- 圧縮後の最小次数が 4096 以上で、有効な項の数が上の上限（16 個または 4 個）以下なら、ブロック内の参照先はすべてブロックより前で確定済みです。積和を先にまとめて計算し、積和が 0 の位置は割り算ごと省きます。
- この場合、非零の係数がまだ少ない間（圧縮後の長さ $m$ の $1/32$ 以下）は、非零の位置の列を保持し、各項について必要な寄与だけを加算します。多くなると、ブロック全体を走査する方法に切り替えます。

### AVX2 の経路

次の条件をすべて満たすときに、自動で選ばれます。長さと次数は、圧縮した後の値で判定します。

| 項目 | 条件 |
| --- | --- |
| ビルド | x86-64 の GCC / Clang。`MODINT_PORTABLE` を `ModInt.hpp` の include より前に定義すると、常にスカラーになる |
| 型 | このライブラリの `StaticModInt`・`DynamicModInt`。ACL の `modint` は対象外 |
| CPU | 実行時に AVX2 が使える |
| 法 | 奇数で $M<2^{30}$ |
| 長さ | 圧縮後の長さ $m\ge4096$ |
| 項数 | 有効な項が 16 個以下 |
| 次数 | 最大次数が 16 以下（近い項）、または最小次数が 16 以上 4096 未満（遠い項） |

16 個以下の積を 64 bit に足し込み、その和に Montgomery 剰余を 1 回だけ使います。法が $2^{30}$ 未満で、足し込む積が 16 個以下であることは、この和が 64 bit に収まるための条件です。

## 考え方

### 漸化式

$g=\exp(f)$ は $g^{\prime}=f^{\prime}g$ を満たすので、両辺に $x$ を掛けて係数を比べます。

$$g_0=1,\qquad i\,g_i=\sum_{j\le i}jf_j\,g_{i-j}\quad(1\le i<n)$$

有効な項が $k$ 個なら、1 つの係数は $O(k)$ 回の積で決まります。

### 次数の圧縮

有効な項の次数の最大公約数を $s$ とすると、$f(x)=h(x^s)$ と書けて、$\exp(f)(x)=\exp(h)(x^s)$ です。$\exp(h) \bmod y^m$ を求め、その $i$ 番目の係数を $g_{si}$ に置き、それ以外を 0 にします。長さ $n$ の計算が $m=\lceil n/s\rceil$ になります。次数が $n$ 以上の項と係数 0 の項は、最大公約数に含めません。

### AVX2 の経路の解き方

16 項ずつの区間に分けて求めます。区間の先頭の添字を $i$、区間の係数を $G(x)=\sum_{t=0}^{15}g_{i+t}x^t$ とします。$D=x\frac{d}{dx}$、$A=Df=\sum_j jf_jx^j$ とすると、漸化式は $Dg=Ag$ です。区間より前の係数からの寄与を $H$ とすれば、次が成り立ちます。

$$(i+D)G\equiv AG+H\pmod{x^{16}}$$

$F=\exp(f)$、$Q=1/F$（どちらも $\bmod\ x^{16}$）とします。$DF=AF$ なので、$G=FK$ と置くと左辺から $AG$ を引いたものが $F\,(i+D)K$ になり、$(i+D)K=QH$ が得られます。

$$G=F\,(i+D)^{-1}\,Q\,H$$

$(i+D)^{-1}$ は、$t$ 番目の係数を $i+t$ で割るだけです。

- **近い項**（最大次数が 16 以下で、最小次数が 16 未満）: 区間の中の係数が互いに依存しますが、この式の $F$ と $Q$ がその依存を解消します。$F$ と $Q$ は最初に 1 回だけ、16 項までの漸化式で求めます。直前の 16 個以内の係数から $QH$ を作る変換と、$F$ を掛ける変換は、$i$ によらない固定の $16\times16$ の行列です。区間ごとに変わるのは割る数 $i+t$ だけです。
- **遠い項**（最小次数が 16 以上）: $A\equiv0\pmod{x^{16}}$ なので $F=Q=1$ で、$G=(i+D)^{-1}H$ だけが残ります。$H_t=\sum_j jf_j\,g_{i+t-j}$ はすべて区間より前の係数なので、16 個を独立な積和として同時に求めます。有効な項の集合が区間の中で変わらないよう、項の次数で区間を区切り、端数の位置はスカラーで求めます。

## Verify

- [`tests/verify/modint/exp_of_formal_power_series_sparse.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/modint/exp_of_formal_power_series_sparse.test.cpp.html): [Library Checker `exp_of_formal_power_series_sparse`](https://judge.yosupo.jp/problem/exp_of_formal_power_series_sparse)。`ModInt998244353` で、`n k` と `k` 組の `(次数, 係数)` を読み、`sparse_fps_exp(n, terms)` の結果を空白区切りで出力します。

回帰テストは `tests/modint_series.cpp` です。次数を圧縮せず、1 項ずつ $g^{\prime}=f^{\prime}g$ を解いた結果と、次数の境界（16 前後、4096 前後）、複数の素数の法、ACL の `modint`、例外の各ケースを比べます。
