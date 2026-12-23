---
title: Functional Graph Group
documentation_of: //Graph/FunctionalGraphGroup.hpp
---

## 概要

関数グラフ（各頂点の行き先がちょうど 1 つ）で、$v$ から $k$ 回動くあいだに通る頂点の値の積を、値が**群**（逆元がある）の場合に求めます。$k$ は $2^{64}-1$ まで使えます。非可換でも構いません。

- 逆元がある（和、XOR、乗法群、置換や可逆な関数の合成など）: `FunctionalGraphGroup`。構築は $O(N)$ 時間・空間で、値に関する前計算は頂点あたり 1 個の積だけです。
- 逆元がない（最小値、一般の行列積など）: [FunctionalGraphMonoid](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphMonoid.hpp.html)
- 移動先だけ、サイクル情報だけ: [FunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraph.hpp.html)
- 辺や値を更新する、終端 $-1$ がある: [DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html)

流入木では「頂点からサイクルに入る直前までの積」に、先祖の積の逆元を右から掛けて区間の積を作ります。サイクルでは「先頭からの累積積」の逆元を左から掛けて作ります。周回は同じ積の繰り返し二乗です。

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "Graph/FunctionalGraphGroup.hpp"

long long add(long long a, long long b) { return a + b; }
long long zero() { return 0; }
long long neg(long long x) { return -x; }

int main() {
    // 0 -> 1 -> 2 -> 1 -> 2 -> ...（1, 2 が閉路）
    FunctionalGraphGroup<long long, add, zero, neg> fg({1, 2, 1}, {10, 20, 30});

    auto [v, sum] = fg.jump(0, 5);
    std::cout << v << ' ' << sum << '\n';                 // 1 110（10+20+30+20+30）
    std::cout << fg.prod(0, 2, 4) << '\n';                // 50（訪問順 [2,4) の頂点 2, 1 の値 30+20）
    auto [w, big] = fg.jump(0, 1'000'000'000'000);
    std::cout << w << ' ' << big << '\n';                 // 2 24999999999980
    std::cout << fg.graph().dist_to_cycle(0) << ' ' << fg.graph().cycle_size(0) << '\n';   // 1 2
}
```

## 構築

```cpp
template<class S, auto op, auto e, auto inv>
class FunctionalGraphGroup;

FunctionalGraphGroup();                                                   // 頂点数 0
FunctionalGraphGroup(const std::vector<int>& P, const std::vector<S>& V);
void build(const std::vector<int>& P, const std::vector<S>& V);
```

- $P_i$ は $0\le P_i<N$（$-1$ は不可）で、外れると `std::invalid_argument` です。`V.size() != P.size()` も `std::invalid_argument` です。$N=0$ は構築できますが、問い合わせられる頂点はありません。
- `op` は結合的です。`e()` は左右どちらから掛けても変わらない単位元で、`inv(a)` は `op(a, inv(a)) == op(inv(a), a) == e()` を満たす両側逆元とします。交換法則は不要です。`S` はコピーと代入ができれば十分で、既定構築できなくても構いません。
- 演算・逆元・コピーは定数時間とします。
- `op`、`e`、`inv` は関数を非型テンプレート引数で渡します（C++20 なら capture のない constexpr ラムダも可）。

`FunctionalGraphGroup.hpp` は `FunctionalGraphMonoid.hpp` を読み込み、2 つの型は同じ実装を共有します（`inv` の有無だけが違います）。

## 操作

$d$ は `graph().dist_to_cycle(v)`（サイクルに入るまでの回数）、$c$ は $v$ が着くサイクルの長さです。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `graph()` | 分解済みの `FunctionalGraph`（const 参照）。サイクルや距離の問い合わせに使う | $O(1)$ |
| `to(v,k)` | $k$ 回移動した先 | $k\ge d$ で $O(1)$、$k<d$ で $O(1+\log N)$ |
| `prod(v,k)` | 通った最初の $k$ 頂点（$v$ を含み移動先を含まない）の積 | $k<d$ で $O(1+\log N)$、$k\ge d$ で $O(1+\log(k/c+1))$ |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積 | `to(v,l)` と `prod(·,r-l)` の合計 |
| `jump(v,k)` | `pair(移動先, 積)` | `prod(v,k)` と同じ |

- 回数は `uint64_t` で、符号付きの負数を渡すと大きな値に変換されます。0 回の積は `e()` です。
- $l>r$ は `std::invalid_argument`、頂点が範囲外なら `std::out_of_range` です。
- 積は訪問順に `op(左, 右)` で結合します。
- `to(v,k)` は `graph().jump(v,k)` と同じ値です。

## 計算量

構築は $O(N)$ 時間・空間です。`FunctionalGraph` が入次数 0 の頂点から順に取り除き（Kahn 法）、残ったサイクルを列挙し、流入木を再帰を使わない重軽分解で並べます。その上で、積を頂点ごとに 1 つ前計算します（`op` の呼び出しは $N$ 回以下）。保持する値は $N$ 個です（`FunctionalGraphMonoid` は $4N$ 個）。サイクルから最も遠い頂点までの距離には依存しません。

問い合わせは表の通りです。`inv` は 1 回の問い合わせで高々 1 回しか呼ばれません。`graph()` から使える `FunctionalGraph` の問い合わせの計算量は、そのページを参照してください。

## 仕組み

`FunctionalGraph` が頂点をサイクルと、サイクルに流れ込む木に分けます。サイクルの頂点は `graph().get_cycle(id)` が返す順（行き先の向き）に $s_0,s_1,\dots,s_{c-1}$ と並びます。頂点ごとの積 $\mathrm{pre}[v]$ は次のとおりです。

- サイクル上の頂点: $s_0$ から自分までの積（自分を含む）。
- 流入木の頂点: 自分から、サイクルに入る直前の頂点までの積（自分を含む）。サイクルに直接つながる頂点では自分の値だけです。

$v$ から $k$ 回動く積 `jump(v,k)` は、次のように分けます。

1. $k<d$（木の中）: $k$ 個上の先祖 $u$ を重軽分解で求めます。積は $\mathrm{pre}[v]\cdot\mathrm{pre}[u]^{-1}$ です。
2. $k\ge d$: 最初の積は、$d>0$ なら入口までの $d$ 頂点の積 $\mathrm{pre}[v]$、$d=0$（$v$ がサイクル上）なら $\mathrm{pre}[v]$ ではなく $e()$ です。残りの $m=k-d$ 個は、入口 $s_p$ から始まるサイクル上の積で、$m=0$ ならここで終了します（積は最初の積のまま）。以下では $\mathrm{pre}[s_{-1}]^{-1}=e()$ とし、$p=0$ では逆元側を両方の式で $e()$ として扱います（逆元は呼びません）。
   - $m<c-p$（末尾を越えない）なら、$\mathrm{pre}[s_{p-1}]^{-1}\cdot\mathrm{pre}[s_{p+m-1}]$ です。
   - そうでなければ、まず $s_p$ から $s_{c-1}$ までの積 $\mathrm{pre}[s_{p-1}]^{-1}\cdot\mathrm{pre}[s_{c-1}]$ を取ります。残りを $m'=m-(c-p)$ とし、$s_0$ から始まる 1 周の積 $P=\mathrm{pre}[s_{c-1}]$ を $\lfloor m'/c\rfloor$ 乗して（二分累乗）掛け、最後に端数 $r=m' \bmod c$ 個の積 $\mathrm{pre}[s_{r-1}]$ を掛けます（$r=0$ なら不要）。

周回を $s_0$ から数え直すので、非可換でも積の順序は保たれます。同じ $P$ の冪どうしは交換できるため、二分累乗でも崩れません。

## 注意

- 大きな $k$ では積に現れる値の個数も巨大になります。`long long` の和では、値次第で符号付きオーバーフロー（未定義動作）が起こりえます（必ず起こるわけではありません）。`unsigned` 型の加算は数学上の正確な和ではなく $2^w$ を法とする剰余なので、剰余でよい問題にだけ使えます。
- 逆元が計算できない、または高コストなら `FunctionalGraphMonoid` を使ってください。逆元の呼び出しは 1 回の問い合わせで高々 1 回です。
- 辺や値を更新したいとき、または行き先が終端（$-1$）の頂点があるときは、[DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) を使います。`FunctionalGraphGroup` は $P_i=-1$ を受け付けません。また、負の回数を黙って大きな値に変換しますが、`DynamicDoubling` は `std::invalid_argument` にします。
- ABC241 E（`tests/verify/doubling/abc241_e.test.cpp`）では、`FunctionalGraphMonoid` と結果を突き合わせて検証しています。`tests/doubling.cpp` は、逆元付きの非可換なアフィン変換（法 101）で `Doubling` と答えを比較し、`tests/doubling_static_graph.cpp` は、サイクルや木の形を変えながら $2^{64}-1$ 回までの結果と $N=0$ を確認します。
