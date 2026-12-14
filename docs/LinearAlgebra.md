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

- 体の演算が必要です。`AddMulOps<T>` では `T(1)/x` が非零元の逆元になることが条件です。組み込み整数型、ACL の合成数を法とする `static_modint` はコンパイル時に拒否し、`dynamic_modint` の非素数の法は `std::domain_error` にします。独自の体では半環の操作に加え `Ops::sub`, `Ops::inv`、零判定用の `==` が必要です。
- `eps` は浮動小数点だけで使い、modint などの厳密な型では無視します。浮動小数点で負の `eps`（NaN を含む）を `std::invalid_argument` にするのは、行数 $N\geq1$ かつ係数の列数が 1 以上の消去だけです。$N=0$ または係数の列数が 0 のときは `eps` を検査する前に戻るため、例外は出ません。$\mathbb{F}_2$ は `XorAndOps<bool>` で扱えますが、`XorAndOps<unsigned>` や `MinPlusOps` は体ではなく、消去法はコンパイルできません。
- 浮動小数点では各行の係数の初期最大絶対値を $s_i$ とし、$\lvert a_{ij}\rvert/s_i$ が最大の行を選びます。$s_i=0$ の行は候補から外し、$\lvert a_{ij}\rvert\leq \mathrm{eps}\,s_i$ は 0 とみなします。既定値は `64 * std::numeric_limits<T>::epsilon()` です。`solve` の解なし判定も同じ許容誤差で、拡大した右辺の残差が $\mathrm{eps}\,s_i$ 以下なら 0 とみなします。悪条件の行列では桁落ちで階数や解の判定が変わり得ます。有限体では厳密に比較します。
- $0\times M$ の方程式は全変数が自由です。$N\times0$ の方程式は右辺が零のときだけ空ベクトルを解に持ちます。この 2 つは消去の早期 return の対象で、上の残差の許容誤差は使いません。$N\times0$ の右辺は、浮動小数点でも `==` による厳密な零判定です。拡大後の列数も `int` に収めてください。
- 消去時間は $O(1+NM(1+r))$、追加空間は $O(1+NM)$ です。`solve` は列数を $M+1$、`inv` は $2N$ として計算します。基底を出力する時間・空間は核で $O(M(M-r))$、像で $O(Nr)$ が加わります。動的な法 $p$ の素数判定には $O(\sqrt p)$ 時間を使います。
- 前進消去と簡約化は共通の行操作を使い、階数・行列式・像では上側の消去を省きます。固定法の modint はピボットごとに逆元を 1 回計算し、非ピボット行の剰余は [行列積と同じ上界](https://mkr33m.github.io/mkreem_library/Math/MatrixProduct.hpp.html) で遅らせます。
