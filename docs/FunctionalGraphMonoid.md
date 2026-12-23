---
title: Functional Graph Monoid
documentation_of: //Graph/FunctionalGraphMonoid.hpp
---

## 概要

関数グラフ（各頂点の行き先がちょうど 1 つ、$i\to P_i$）で、$v$ から $k$ 回動くあいだに通る頂点の値のモノイド積を求めます。$k$ は $2^{64}-1$ まで使えます。非可換な演算でも構いません。

- 逆元がない演算（最小値、行列積、関数合成など）で、大きな $k$ を扱う: `FunctionalGraphMonoid`
- 逆元がある（和、XOR、群の積など）: 保持する値が少ない [FunctionalGraphGroup](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphGroup.hpp.html) も使えます。
- 移動先だけ、サイクル情報だけが必要: [FunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraph.hpp.html)
- 終端 $-1$ がある、または $k$ が小さい: [Doubling](https://mkr33m.github.io/mkreem_library/Algorithm/Doubling.hpp.html)
- 辺や値を途中で更新する、または終端 $-1$ がある: [DynamicFunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/DynamicFunctionalGraph.hpp.html)。[DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) は別名ではなく、その派生クラスです。計算量は償却になります。

経路を「サイクルに入るまでの部分」「サイクルの残りの部分」「サイクルの整数周回」「余り」に分けます。周回は同じ積の繰り返し二乗で計算します。

`FunctionalGraphMonoid` と `FunctionalGraphGroup` は、このヘッダーにある共通の実装（積の持ち方だけが違う）から作られています。構築時間・空間はどちらも $O(N)$ です。

## 使用例

```cpp
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>
#include "Graph/FunctionalGraphMonoid.hpp"

long long add(long long a, long long b) { return a + b; }
long long zero() { return 0; }
long long mn(long long a, long long b) { return a < b ? a : b; }
long long inf() { return std::numeric_limits<long long>::max(); }

constexpr long long MOD = 998244353;
struct Affine { long long a, b; };  // x -> a x + b
// f を先に、g を後に適用した合成。訪問順に op(左, 右) で結合される
Affine compose(Affine f, Affine g) { return {g.a * f.a % MOD, (g.a * f.b + g.b) % MOD}; }
Affine identity() { return {1, 0}; }

int main() {
    // 0 -> 1 -> 2 -> 1 -> 2 -> ...（サイクルは 1, 2）
    std::vector<int> p{1, 2, 1};

    // 和: 逆元はあるが、Monoid 版でも使える
    FunctionalGraphMonoid<long long, add, zero> sum(p, {10, 20, 30});
    auto [v, s] = sum.jump(0, 1000000000000000ULL);
    std::cout << v << ' ' << s << '\n';
    std::cout << sum.graph().cycle_size(0) << '\n';

    // 最小値: 逆元がない
    FunctionalGraphMonoid<long long, mn, inf> low(p, {10, 20, 30});
    auto [u, m] = low.jump(0, UINT64_MAX);
    std::cout << u << ' ' << m << '\n';
    std::cout << low.prod(1, UINT64_MAX) << '\n';

    // アフィン変換の合成: 非可換
    std::vector<Affine> f = { {2, 1}, {3, 0}, {1, 5} };
    FunctionalGraphMonoid<Affine, compose, identity> aff(p, f);
    Affine all = aff.prod(0, 5);       // 頂点 0, 1, 2, 1, 2 の順に適用
    Affine mid = aff.prod(0, 2, 5);    // 訪問順の [2,5) = 頂点 2, 1, 2
    std::cout << all.a << ' ' << all.b << '\n';
    std::cout << mid.a << ' ' << mid.b << '\n';
}
```

出力は次のとおりです。

```
2 24999999999999980
2
1 10
20
18 29
3 20
```

- 1 行目: $10^{15}$ 回動くと頂点 0 の後にサイクルを $(10^{15}-1)$ 頂点分進み、頂点 2 に着きます。和は $10+500000000000000\cdot20+499999999999999\cdot30$ です。
- 3, 4 行目: $2^{64}-1$ 回動いても、通る頂点は 0, 1, 2 だけなので最小値はすぐ決まります。0 からだと 10、1 からはサイクルだけなので 20 です。3 行目は（移動先, 最小値）です。
- 5 行目: $x=1$ に 0, 1, 2, 1, 2 の順で関数を適用すると $x\to3\to9\to14\to42\to47$ で、$18\cdot1+29=47$ と一致します。
- 6 行目: 頂点 2, 1, 2 の順に適用した合成で、$x=1$ なら $6\to18\to23$、$3\cdot1+20=23$ です。

## 構築

```cpp
template<class S, auto op, auto e>
class FunctionalGraphMonoid;

FunctionalGraphMonoid();
FunctionalGraphMonoid(const std::vector<int>& P, const std::vector<S>& V);
void build(const std::vector<int>& P, const std::vector<S>& V);
```

- $P_i$ は $0\le P_i<N$ です（$-1$ は不可）。外れると `std::invalid_argument` です。`V.size() != P.size()` も `std::invalid_argument` です。
- `op` は結合的な二項演算で、`e()` は単位元を返す関数です。どちらも関数として渡します（非型テンプレート引数）。交換法則は不要で、`S` は既定構築できなくても構いません。
- `op`、`e`、`S` のコピーと代入は定数時間で、例外を投げないものとします。
- `build` を呼び直すと全体を作り直します。`graph()` が返す参照は同じメンバを指し続けますが、中身は作り直されるため、以前に得たサイクルなどへの個別の参照は無効になります。
- 空のグラフ（$N=0$）も作れますが、問い合わせられる頂点がありません。

## 操作

| 操作 | 内容 | 時間（最悪） |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `graph()` | 分解済みの `FunctionalGraph`（const 参照）。サイクルや距離の問い合わせに使う | $O(1)$ |
| `to(v,k)` | $k$ 回移動した先 | $O(1+\log N)$ |
| `jump(v,k)` | `pair(移動先, 積)` | $O(1+\log N+\log(k/c+1))$ |
| `prod(v,k)` | 通った最初の $k$ 頂点（$v$ を含み移動先を含まない）の積 | 同上 |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積 | 同上（$k$ を $r-l$ とする） |

（$c$ は $v$ が行き着くサイクルの長さ。`to` は `op` を呼びません。）

- 回数は `uint64_t` です。符号付きの負数を渡すと、エラーにならずに大きな値に変換されます。0 回の積は `e()` です。
- $l>r$ は `std::invalid_argument`、頂点が $0..N-1$ の外なら `std::out_of_range` です（$k=0$ でも検査されます）。
- 積は訪問順に `op(左, 右)` で結合します。非可換でも順序は保たれます。
- `to(v,k)` は `graph().jump(v,k)` と同じ値です。

## 計算量

- 構築は時間・空間とも $O(N)$ で、`op` を $O(N)$ 回呼びます。保持する値は約 $4N$ 個です（入口までの積または累積積 $N$、先頭側の積 $N$、区間木 $2N$）。`FunctionalGraph` 自体も $O(N)$ です。
- `to` は、流入木の中を進むときに重い道を乗り換える回数が $O(\log N)$、サイクルに着いた後は剰余だけなので $O(1)$ です。
- `jump` と `prod` は、$k$ が入口までの距離より小さければ $O(1+\log N)$ 回の `op` です。それ以上なら、入口までの積、サイクルの接尾積、接頭積で定数回、周回で $O(\log(k/c+1))$ 回の `op` を使います。最初の接尾の途中で移動が終わる場合（$k-d$ 頂点分だけ進む場合）は、入口が位置 $s=0$ なら接頭積で済み、$s>0$ なら区間木の問い合わせで $O(\log N)$ 回かかります。進む頂点が 0 個なら、入口までの積（$d=0$ なら単位元）だけです。周回の `op` は $k=2^{64}-1$ でも 128 回未満です。
- 表の時間はすべて最悪時間で、償却ではありません。

## アルゴリズム

`FunctionalGraph` は、入次数 0 の頂点から順に取り除いて（Kahn 法）サイクルを見つけ、サイクルへ流れ込む木（流入木）を重軽分解します。重い道は配列上で連続し、進む向きは添字が減る向きです。サイクルも 1 本の道として同じ配列に並べます。ここに次の積を前計算します。積は進む向きに結合します。

| 頂点 | 前計算 1 | 前計算 2 |
| --- | --- | --- |
| 流入木の頂点 $v$ | $v$ からサイクルの入口の 1 つ手前までの積 | $v$ から自分の重い道の先頭（含む）までの積 |
| サイクル上の位置 $i$ の頂点 | 位置 0 から $i$ までの接頭積 | 位置 $i$ から末尾までの接尾積 |

さらに、上の配列に対して任意の区間の積を返す区間木（$2N$ 要素）を持ちます。区間は 1 本の重い道（またはサイクル）の中だけで使うので、道をまたぐ節は計算を省きます。

$d$ を `dist_to_cycle(v)`、$c$ をサイクルの長さ、$s$ を入口のサイクル内の位置として、`jump(v,k)` は次のように求めます。

1. $k<d$（まだ流入木の中）: 重い道を乗り換えながら、道の先頭までの積をつないで上ります。最後の端数だけ区間木で求めます。乗り換え（軽い辺）は $O(\log N)$ 回です。
2. $k\ge d$:
   1. 入口までの積。$d=0$ なら単位元です。
   2. サイクルの位置 $s$ から末尾までの接尾積。途中で尽きるなら、$k-d$ 頂点分だけを求めます（$s=0$ なら接頭積、区間木は $s>0$ のとき。0 頂点なら単位元で、入口までの積だけが残ります）。
   3. この時点で位置 0 に戻っているので、残りを $c$ 頂点ごとに分けます。位置 0 から始まる 1 周の積を、周回数だけ繰り返し二乗で掛けます。
   4. 余りは、位置 0 からの接頭積です。

接尾積を使い切ると位置 0 に戻るので、周回に使う 1 周の積は常に位置 0 から始まるものです。入口の位置から始まる周回の積を別に持たなくても、非可換な演算で順序が正しくなります。周回数は、先に入口までと接尾の分を引いてから割るので、$k=2^{64}-1$ でも桁あふれしません。

`FunctionalGraphGroup` は、先頭側の積と区間木の代わりに、逆元を使って接頭積から任意の区間を作ります。保持する値は $N$ 個で済みます。

## 注意

- $k$ が巨大なとき、積に現れる値の個数も巨大になります。`long long` の和などでは、値次第で符号付きオーバーフロー（未定義動作）が起こりえます（必ず起こるわけではありません）。`unsigned long long` の加算は数学上の正確な和ではなく $2^{64}$ を法とする剰余です。剰余でよい問題か、mod 付きの値の型にだけ使ってください。
- `op` が定数時間でない型（文字列の連結や大きな行列など）では、上の時間は `op` の回数で数えたものです。
- 辺や値を更新したい、あるいは行き先に終端 $-1$ を置きたい場合は、この静的なクラスでは扱えません。[DynamicFunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/DynamicFunctionalGraph.hpp.html) の `set_next` と `set_value`、または [DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) を使ってください。

## 検証

ABC241 E のような問題（周期がある足し算）は `FunctionalGraphMonoid` で解けます。[`tests/verify/doubling/abc241_e.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/doubling/abc241_e.test.cpp.html)（[AtCoder ABC241 E](https://atcoder.jp/contests/abc241/tasks/abc241_e)）では、`FunctionalGraphGroup` の結果と突き合わせています。
