---
title: LinearAlgebra
documentation_of: //Math/LinearAlgebra.hpp
---

連立一次方程式には `A.solve(b)`、一次独立な列を選ぶときは `A.image()` を使います。`Math/Matrix.hpp` をインクルードすると、このヘッダーの解型 `LinearSolution<T>` と消去法を [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) のメンバ関数から使えます。大きな $\mathbb{F}_2$ 行列には [BinaryMatrix](https://mkr33m.github.io/mkreem_library/Math/BinaryMatrix.hpp.html) が適しています。

## 使用例

```cpp
#include <atcoder/modint>
#include "Math/Matrix.hpp"
#include <cassert>

int main() {
    using mint = atcoder::modint998244353;
    Mat<mint> a = { {1, 2, 3}, {0, 1, 1} };
    auto s = a.solve({4, 1});
    assert(s && !s->unique() && a.rank() == 2);
    assert(s->particular == std::vector<mint>({2, 1, 0}));
    assert(s->basis[0] == std::vector<mint>({-1, -1, 1}));
    auto b = a.submatrix(0, 2, 0, 2);
    assert(b.det() == 1 && b * *b.inv() == Mat<mint>::identity(2));
}
```

この例の解全体は $(2,1,0)+t(-1,-1,1)$ です。$t$ は体の任意の元です。

## API

$A$ は $N\times M$ 行列、階数は $r$ です。すべて元の行列を変更せず、末尾の引数 `long double eps` を省略できます。

| 呼び出し | 結果 |
| --- | --- |
| `gaussian_elimination(eps)` | 各ピボットを 1 にし、その下を 0 にした行階段形 |
| `rref(eps)` | さらに各ピボットの上も 0 にした簡約行階段形 |
| `rank(eps)` | 階数を `int` で返す |
| `det(eps)` | 正方行列の行列式を `T` で返す。空の行列式は 1 |
| `inv(eps)` | 正方行列の逆行列を `std::optional<Matrix>` で返す。特異なら `std::nullopt` |
| `solve(b,eps)` | 長さ $N$ の `std::vector<T>` に対する $Ax=b$ の解。解なしは `std::nullopt` |
| `kernel(eps)` | 長さ $M$ のベクトル $M-r$ 本からなる核の基底 |
| `image(eps)` | 元の行列からピボット列を順に取った長さ $N$ のベクトル $r$ 本 |

`solve` の戻り値は `std::optional<LinearSolution<T>>` です。`particular` は自由変数をすべて 0 にした特解、`basis` は自由変数を左から一つずつ 1 にした同次方程式の解です。`unique()` は基底が空のときに真を返します。基底はすべて `std::vector<std::vector<T>>` です。

## 条件と計算量

- 体の演算が必要です。`AddMulOps<T>` では `T(1)/x` が非零元の逆元になることが条件です。組み込み整数型、合成数を法とする固定法 modint（ACL の `static_modint`、[ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) の `StaticModInt<M>`）はコンパイル時に拒否し、動的法 modint（ACL の `dynamic_modint`、自前の `DynamicModInt<Id>`・`ModInt`）の非素数の法は `std::domain_error` にします。独自の体では半環の操作に加え `Ops::sub`, `Ops::inv`、零判定用の `==` が必要です。
- `eps` は浮動小数点だけで使い、modint などの厳密な型では無視します。浮動小数点で負の `eps`（NaN を含む）を `std::invalid_argument` にするのは、行数 $N\geq1$ かつ係数の列数が 1 以上の消去だけです。$N=0$ または係数の列数が 0 のときは `eps` を検査する前に戻るため、例外は出ません。$\mathbb{F}_2$ は `XorAndOps<bool>` で扱えますが、`XorAndOps<unsigned>` や `MinPlusOps` は体ではなく、消去法はコンパイルできません。
- 浮動小数点では各行の係数の初期最大絶対値を $s_i$ とし、$\lvert a_{ij}\rvert/s_i$ が最大の行を選びます。$s_i=0$ の行は候補から外し、$\lvert a_{ij}\rvert\leq \mathrm{eps}\,s_i$ は 0 とみなします。既定値は `64 * std::numeric_limits<T>::epsilon()` です。`solve` の解なし判定も同じ許容誤差で、拡大した右辺の残差が $\mathrm{eps}\,s_i$ 以下なら 0 とみなします。悪条件の行列では桁落ちで階数や解の判定が変わり得ます。有限体では厳密に比較します。
- $0\times M$ の方程式は全変数が自由です。$N\times0$ の方程式は右辺が零のときだけ空ベクトルを解に持ちます。この 2 つは消去の早期 return の対象で、上の残差の許容誤差は使いません。$N\times0$ の右辺は、浮動小数点でも `==` による厳密な零判定です。拡大後の列数も `int` に収めてください。
- 消去時間は $O(1+NM(1+r))$、追加空間は $O(1+NM)$ です。`solve` は列数を $M+1$、`inv` は $2N$ として計算します。基底を出力する時間・空間は核で $O(M(M-r))$、像で $O(Nr)$ が加わります。動的な法 $p$ の素数判定には $O(\sqrt p)$ 時間を使います。静的素数 modint の専用版は、この拡大後の行列と同じ要素数の 64 ビット整数（8 バイト × 要素数）を別に確保します。
- 汎用版では前進消去と簡約化が共通の行操作で、階数・行列式・像は上側の消去を省きます。浮動小数点ではピボット行をピボットで割り、そのほかの型ではピボットごとに `Ops::inv` を 1 回だけ呼びます。静的素数 modint は次の専用版を使います。

## 静的素数 modint の専用版

`AddMulOps<atcoder::static_modint<p>>` または `AddMulOps<StaticModInt<p>>` で $p$ が素数のときは、汎用版の代わりに専用の消去を使います。`atcoder::modint998244353`、`atcoder::modint1000000007`、`ModInt998244353`、`ModInt1000000007` が該当します。`atcoder::modint` や `ModInt` などの動的法 modint、浮動小数点型、独自の体、`AddMulOps` を継承した独自の `Ops` は、1 要素ずつ `Ops` の演算で更新する汎用版のままです。ピボットは現在の行以降で最初に非零となる行を選び、行を入れ替えるたびに行列式の符号を反転します。このため有限体では、汎用版と同じ行列・階数・行列式が得られます。

1. 拡大後の行列を、値を $[0,p)$ に収めた 64 ビット整数の作業領域に写します。
2. 係数の列を左から最大 $B$ 列ずつのパネルに区切ります。$D=\lfloor 2^{63}/p\rfloor p$ とすると $B=\min(8,\lfloor D/(p-1)^2\rfloor)$ です。$p=998244353$ や $10^9+7$ では 8、$2^{31}-1$ では 2 です。
3. ピボットが決まるたびに、下の行はパネル内の列だけをすぐ更新します。消去係数 $-a_{ij}$ は、そのピボット列の位置に書き残します。
4. パネルより右の列（残りの係数、`solve` の右辺、`inv` の $I$ 側）は、その行が次のピボットになる直前か、パネルの最後にまとめて更新します。記録した係数との積を最大 $B$ 個、剰余を取らずに足し、$2^{63}$ 以上なら $D$ を引いて戻します。安全性の根拠は[行列積](https://mkr33m.github.io/mkreem_library/Math/MatrixProduct.hpp.html)の遅延剰余と同じです。
5. ピボット行の末尾に続く零の列は、更新の範囲から外します。範囲はパネルごとに数え直すので、$[A\mid I]$ のように右側に零が多い間は、更新する列数が小さくなります。
6. `rref`・`inv`・`solve`・`kernel` の上側の消去は、前進消去のあとの後退代入で行います。計算するのはピボットでない列（自由変数の列と右辺）だけで、ピボット列は最後に単位行列として書き込みます。`rank`・`det`・`image` は、この書き戻しをしません。

まとめて足す更新は、x86-64 の GCC / Clang で更新する列数が 16 以上のとき、実行時に AVX2 を判定して使います。使えない環境では同じ計算を通常のループで行い、結果は変わりません。

拡大後の列数を $W$（`solve` は $M+1$、`inv` は $2N$、ほかは $M$）とすると、時間は汎用版と同じ $O(1+NW(1+r))$ です。作業領域は 64 ビット整数 $NW$ 個のほか、行へのポインタ $N$ 個と、後退代入用の長さ $W-r$ の配列 2 本です。空の行列と係数が 0 列の場合は、作業領域を作る前に戻ります。
