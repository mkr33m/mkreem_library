---
title: macros
documentation_of: //Others/macros.hpp
---

## 概要

ループ、境界探索、最大・最小値の更新などを短く書けます。よく使う `rep`、`lwb`、`upb`、`chmin`、`chmax` の挙動を次の例で確認できます。このヘッダーは単独で `#include` でき、使う標準ヘッダーは内部で読み込みます。

## 使用例

```cpp
#include "Others/macros.hpp"

std::vector<int> a{2, 4, 4, 7};
int first = lwb(a, 4);  // 1。最初の 4 以上。
int right = upb(a, 4);  // 3。最初の 4 より大きい値。
int best = -1;
rep(i, 0, right) {
    chmax(best, a[i]);
}
// best == 4。

int x = 12;               // 0b1100
int t = tbit(x, 2);       // 1。下位から 2 番目のビット。
ll m = bit(x, 2);         // 4。同じビットだけを残した値。
bool in = inr(0, x, 12);  // false。0 <= 12 < 12 ではない。
bool ein = einr(0, x, 12);  // true。0 <= 12 <= 12。

VVC(grid, int, 2, 3, -1);  // 2 行 3 列で、すべて -1。
// grid.size() == 2, grid[1].size() == 3, grid[1][2] == -1
```

部分集合の列挙は `0b101`（$5$）を例にすると、次の順に値が出ます。

```cpp
#include "Others/macros.hpp"

std::vector<ll> a, b, c, d;
for_subset(s, 0b101) a.push_back(s);           // 5, 4, 1, 0
for_nonempty_subset(s, 0b101) b.push_back(s);  // 5, 4, 1
for_proper_subset(s, 0b101) c.push_back(s);    // 4, 1, 0
for_each_subset(0b101, [&](ll s) { d.push_back(s); });  // 5, 4, 1, 0

// 早期終了や continue はマクロ版で書く。
for_subset(s, 0b101) {
    if (s == 4) continue;
    if (s == 1) break;
    // s == 5 のときだけここに来る。
}
```

## 型・定数・マクロ

```cpp
using ll = long long;
using lll = __int128_t;
using ld = long double;
template <typename T>
using maxpq = std::priority_queue<T>;
template <typename T>
using minpq = std::priority_queue<T, std::vector<T>, std::greater<T>>;
```

`maxpq` は最大値、`minpq` は最小値を先頭に置く優先度付きキューです。

`<algorithm>`、`<cassert>`、`<functional>`、`<climits>`、`<cmath>`、`<queue>`、`<vector>` はヘッダー内で読み込むため、先にインクルードする必要はありません。

`tbit`、`bit`、`inr`、`einr` は関数テンプレートです。引数は一度だけ評価され、`inr(0, i++, 1)` のような式や、`tbit(1 | 0, 1)` のように優先順位の低い演算子を含む式も、括弧なしで渡せます。`bit` を `FenwickTree<long long> bit(2);` のようにローカル変数名に使うこともできます（その変数のスコープでは関数を呼べません）。

| 名前 | 展開・意味 |
| --- | --- |
| `newl`, `REF` | 改行文字、`const auto&`（マクロ）。 |
| `INF`, `LLINF` | それぞれ $1000390039$、$1000000039000000039$ の番兵定数（マクロ）。 |
| `IMAX`, `IMIN`, `LLMAX`, `LLMIN` | `INT_MAX`, `INT_MIN`, `LLONG_MAX`, `LLONG_MIN` への別名。 |
| `BIT(i)` | `1LL << (i)`。`i` は $0$ から $62$ までを使用します。 |
| `tbit(n, k)`, `bit(n, k)` | 関数。下位から $k$ 番目のビットの $0/1$（`(n >> k) & 1`）、同じビットだけを残したマスク値（`n & (1LL << k)`）。戻り値の型は式の算術変換に従い、`int` の `n` なら `bit` は `long long` です。添字は $0$ 始まりで、`bit` の $k$ は $0$ から $62$ までを使用します。`tbit` は、整数昇格後の `n` の型の幅未満の非負の $k$ が必要です。 |
| `pcnt(x)`, `llpcnt(x)` | GNU 組み込み関数で `unsigned int`、`unsigned long long` に変換した値の立っているビットを数えます。 |
| `PI` | `acosl(-1)` で $\pi$ を求めます。 |
| `inr(l, x, r)`, `einr(l, x, r)` | 関数。それぞれ $l\le x<r$、$l\le x\le r$ の比較で、戻り値は `bool`。引数の型が異なる場合は通常の算術変換で比較します。 |
| `rep(i, a, b)`, `erep(i, a, b)`, `rrep(i, a, b)` | `int` のループで、昇順 $[a,b)$、昇順 $[a,b]$、降順で $a$ から $b$ まで。`repl`, `erepl`, `rrepl` は `long long` 版。 |
| `all(x)`, `rall(x)` | 通常または逆順の始端・終端イテレータの二引数。 |
| `for_subset(sub, mask)` | 非負の `ll` マスク `mask` の部分集合を、`mask` 自身から $0$ まで降順に列挙します（両端を含む）。立っているビットが $k$ 個なら $2^k$ 回です。 |
| `for_nonempty_subset(sub, mask)` | `for_subset` から $0$ だけを除きます。$2^k-1$ 回です。 |
| `for_proper_subset(sub, mask)` | `for_subset` から `mask` 自身だけを除きます。$2^k-1$ 回です。 |
| `UNIQUE(v)` | `v` をソートして隣接する重複を消去します。`v` は複数回展開されるため副作用のない式にします。$N$ 要素で時間 $O(N\log(N+1))$。 |

`VC(name, type, ...)`, `VVC(name, type, a, ...)`, `VVVC(name, type, a, b, ...)`, `VVVVC(name, type, a, b, c, ...)`, `VVVVVC(name, type, a, b, c, d, ...)`, `VVVVVVC(name, type, a, b, c, d, e, ...)` は $1$ から $6$ 次元のベクトルを宣言します。`...` は最内側の `vector` のコンストラクタ引数、他のサイズ引数は外側から順です。`std::vector` を修飾名で展開するため、`using namespace std;` などがなくても使えます。各次元は非負で、中間値とループ更新が型の範囲に収まる必要があります。各引数は展開結果に一度ずつ現れますが、評価順は未規定なので、副作用のない式を使ってください。次節の部分集合のマクロの `mask` は一度だけ評価されます。

## 部分集合の列挙

`mask` の部分集合（`mask` の立っているビットだけを使った値）を数値の降順に列挙する 4 種類があります。どれも `mask` は非負の `ll` です。

| 名前 | 列挙する範囲 | `mask = 0` のとき | `mask = 0b101` のとき |
| --- | --- | --- | --- |
| `for_subset(s, mask)` | 全部分集合 | $1$ 回（$0$） | `5, 4, 1, 0` |
| `for_nonempty_subset(s, mask)` | $0$ を除く | $0$ 回 | `5, 4, 1` |
| `for_proper_subset(s, mask)` | `mask` 自身を除く | $0$ 回 | `4, 1, 0` |
| `for_each_subset<Unroll>(mask, f)` | `for_subset` と同じ | $1$ 回（$0$） | `5, 4, 1, 0` |

### マクロ版

- ループ変数 `s` は `ll` として宣言されます。`break` と `continue` が使えます。
- `mask` の式は開始時に一度だけ評価されます。ループ中に元の変数を書き換えても、列挙には影響しません。
- 入れ子にするときは、内側のマスクに外側の変数を渡せますが、変数名は別にしてください（例: `for_subset(s, m) { for_subset(t, s) { ... } }`）。
- 負のマスクは対象外です。

### `for_each_subset`

```cpp
template <int Unroll = 4, class F>
constexpr void for_each_subset(ll mask, F&& f);
```

- `for_subset` と同じ順に、$0$ も含めて `f(s)` を呼びます。戻り値は無視します。`mask = 0` なら $1$ 回です。`mask` が負なら何も呼びません。
- `f` はコピーされず、参照のまま呼ばれます。状態を持つ関数オブジェクトでも、呼び出し回数などをそのまま保てます。
- `Unroll` は $1, 2, 4, 8, 16, 32$ のいずれかで、既定値は $4$ です。それ以外はコンパイルエラーになります。
- `mask` の下位 $k$ ビットだけがすべて $1$ のときは、`mask` から $0$ まで連続した整数を直接降順にたどります。
- 展開数を大きくしても、常に速くなるとは限りません。コードが増えて逆効果になることもあるので、既定値から始め、必要なら計測して選んでください。
- 途中で止めたい場合や `continue` が欲しい場合は、マクロ版を使ってください。コールバック版は例外を投げる以外に早期終了の手段がありません。

### 計算量

立っているビットが $k$ 個なら、`for_subset` と `for_each_subset` は $2^k$ 回、`for_nonempty_subset` と `for_proper_subset` は $2^k-1$ 回の更新をし、各更新は $O(1)$ です。追加領域は、固定した `Unroll` に対して $O(1)$ です。

部分集合の部分集合を列挙するには、外側を `for_subset(s, mask)`、内側を `for_subset(t, s)` とします。`mask` の立っているビットが $k$ 個なら、内側の本体は全体で $3^k$ 回実行されます。

### 注意

- 部分集合のマクロの `mask` は開始時に一度しか評価されません。評価順が未規定な `VC` 系の注意は、これらには当てはまりません。
- 各 `for` の終了後なら、使用例のように同じループ変数名（`s` など）を再利用できます。
- ループ変数 `s` ごとに内部変数 `subset_mask_internal_s` が宣言されます。`for_subset(s, mask)` の `mask` 式の中で、この名前（`subset_mask_internal_s`）の変数を使わないでください。
- 入れ子にするときは、外側と内側で区別しやすい変数名を使ってください（例: `s` と `t`）。
- 最上位ビット（$2^{62}$）まで使うマスクでも列挙できますが、$k$ が大きいと回数は $2^k$ に増えます。

## 配列と値の操作

```cpp
template <typename T, typename U = T>
int lwb(const std::vector<T>& vec, const U& x);
template <typename T, typename U = T>
int upb(const std::vector<T>& vec, const U& x);
template <typename T>
T max(const std::vector<T>& vec);
template <typename T>
T min(const std::vector<T>& vec);
template <typename T1, typename T2>
bool chmax(T1 &a, const T2& b);
template <typename T1, typename T2>
bool chmin(T1 &a, const T2& b);
```

- `lwb`, `upb` は昇順配列で最初の $x$ 以上、最初の $x$ より大きい値の添字を返します。存在しなければ配列長です。添字は `int` に収めます。`x` の型は `vector` の要素型と異なってもよく、`std::vector<long long>` に `lwb(v, 4)` と `int` を渡せます（比較できる型に限る）。時間 $O(\log(N+1))$。
- `max`, `min` は非空ベクトルの最大値、最小値を返します。時間 $O(N)$。
- `chmax`, `chmin` は `b` が `a` より厳密に大きい、小さい場合にそれぞれ `a` を更新して真を返し、それ以外は偽を返します。比較と代入が $O(1)$ なら時間 $O(1)$ です。

## 角度と座標

```cpp
template <typename T>
T rad(const T& x);
ld calc_arg(ld x, ld y, ld dx = 1, ld dy = 0, bool cw = false);
__int128 cross(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
bool is_clockwise(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
bool is_counter_clockwise(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
bool is_collinear(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
ld rad_to_deg(ld rad);
ld deg_to_rad(ld deg);
bool out_of_grid(const int& i, const int& j, const int& h, const int& w);
```

- `rad` と `deg_to_rad` は度からラジアン、`rad_to_deg` はラジアンから度に変換します。`rad` で精度を保つには浮動小数点型を使います。
- `calc_arg` は非零の $(dx,dy)$ から非零の $(x,y)$ までの角を $[0,2\pi)$ のラジアンで返します。通常は反時計回り、`cw` が真なら時計回りです。
- `cross` は $x_1y_2-y_1x_2$ を返し、`is_clockwise`, `is_counter_clockwise`, `is_collinear` はその値がそれぞれ負、正、ゼロかを返します。積と差は `__int128` に収めます。
- `di4`, `dj4` は右、上、左、下の行・列の差分配列です。`di8`, `dj8` は右から反時計回りの八近傍の行・列の差分です。`out_of_grid` は $(i,j)$ が $[0,h)\times[0,w)$ の外かを返します。

この節の関数はすべて $O(1)$ 時間・追加空間です。
