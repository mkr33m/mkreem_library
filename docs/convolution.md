---
title: 畳み込み（NTT・任意法・long long）
documentation_of: //Math/convolution.hpp
---

2 つの数列 $a,b$ の畳み込み $c_k=\sum_{i+j=k}a_ib_j$（長さ $n+m-1$）を、法を取って、または整数のままで求めます。関数は法で選びます。

- 整数の列で、法が $998244353$: `::convolution(a, b)`
- 整数の列で、法が定数（$1\le\mathrm{Mod}\le2^{31}-1$。合成数でもよい）: `::convolution<Mod>(a, b)`
- modint の列（ACL の `static_modint`、`dynamic_modint` など）: `::convolution(a, b)`。法は型から決まります。
- 整数の列で、法が実行時に決まる: `::convolution_mod(a, b, mod)`
- 法を取らず整数のまま（全ての係数が `long long` に収まるとき）: `::convolution_ll(a, b)`

`#include "Math/convolution.hpp"` だけで使えます（C++17 以上）。ACL には依存しません。modint を渡すときだけ、その型のヘッダ（ACL なら `<atcoder/modint>`）を別に include します。

## 使用例

整数の例です。法を取る呼び出しの結果は `[0, 法)` で、入力は負でもかまいません。

```cpp
#include <cassert>
#include <stdexcept>
#include <vector>
#include "Math/convolution.hpp"

int main() {
    using V = std::vector<int>;
    const V a = {1, 2, 3}, b = {4, 5};

    // 既定の法は 998244353。(1 + 2x + 3x^2)(4 + 5x) = 4 + 13x + 22x^2 + 15x^3
    assert((::convolution(a, b) == V{4, 13, 22, 15}));
    assert(::convolution(a, V{}).empty());  // 空なら空

    // 法は定数で指定できる。(5 - x)(2 - x) = 10 - 7x + x^2 で、-7 は 1000000000
    assert((::convolution<1000000007>(V{5, -1}, V{2, -1}) == V{10, 1000000000, 1}));

    // 法を実行時に決める。合成数でも 1 でもよい
    assert((::convolution_mod(a, b, 10) == V{4, 3, 2, 5}));
    assert((::convolution_mod(a, b, 1) == V{0, 0, 0, 0}));
    const V c = {999999999, 999999999};  // 法 10^9 では -1 と同じ
    assert((::convolution_mod(c, c, 1000000000) == V{1, 2, 1}));
    try {
        (void)::convolution_mod(a, b, 0);  // 法は 1 以上
        assert(false);
    } catch (const std::invalid_argument&) {
    }

    // 法を取らない。係数が long long に収まるなら厳密な値が得られる
    using L = std::vector<long long>;
    assert((::convolution_ll(L{1, -2}, L{3, 4}) == L{3, -2, -8}));
    // (3e9 - x)(2e9 + x)。最大の係数 6e18 は 32 bit を超えるが long long に収まる
    assert((::convolution_ll(L{3000000000LL, -1}, L{2000000000LL, 1})
            == L{6000000000000000000LL, 1000000000LL, -1}));
}
```

modint の例です。ACL の `<atcoder/convolution>` と同時に include しても、`::` を付ければこのライブラリの関数を呼べます。

```cpp
#include <atcoder/convolution>
#include <atcoder/modint>
#include <cassert>
#include <vector>
#include "Math/convolution.hpp"

int main() {
    using mint = atcoder::modint998244353;
    const std::vector<mint> x = {1, 2}, y = {3, 4};
    const std::vector<mint> expected = {3, 10, 8};  // (1 + 2x)(3 + 4x)
    assert(::convolution(x, y) == expected);
    assert(::convolution<998244353>(x, y) == expected);  // 法を明示してもよい
    assert(atcoder::convolution(x, y) == expected);      // ACL 側は atcoder:: を付ける

    // 法を実行時に決める modint。set_mod は値を作る前に呼ぶ
    atcoder::modint::set_mod(10);
    const std::vector<atcoder::modint> p = {1, 2, 3}, q = {4, 5};
    const std::vector<atcoder::modint> r = {4, 3, 2, 5};
    assert(::convolution(p, q) == r);
}
```

`std::vector<std::uint32_t>` を 2 本とも右辺値で渡すと、入力の領域を再利用できる場合があります。法は `::convolution<Mod>` の `Mod`（省略時は $998244353$）で、結果は左辺値で呼んだときと同じです。変換長 $z$（出力長 $n+m-1$ 以上の最小の 2 冪）以上の容量を `reserve` で先に確保してから入力します。

```cpp
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>
#include "Math/convolution.hpp"

int main() {
    using V = std::vector<std::uint32_t>;
    V a, b;
    a.reserve(8);  // 変換長以上の容量。(1 + 2x + 3x^2)(4 + 5x) は長さ 4 なので 4 以上
    b.reserve(8);
    a = {1, 2, 3};
    b = {4, 5};
    const V c = ::convolution(std::move(a), std::move(b));
    assert((c == V{4, 13, 22, 15}));
    // a、b の中身は未規定なので、以後は使わない

    V x = {1, 2};
    assert((::convolution(std::move(x), std::move(x)) == V{1, 4, 4}));  // 同じ入力の自己積
}
```

この長さでは領域を再利用する条件を満たさず、通常の経路で計算します。再利用が働くのは長さが 64 以上の入力などです（詳しくは「仕様と制約」）。

## 操作早見表

$n$、$m$ を `a`、`b` の長さとします。`a` と `b` は同じ型の `std::vector` で、戻り値は長さ $n+m-1$ の `std::vector` です。どちらかが空なら空を返します。

| 呼び出し | 要素型 | 法 | 戻り値の要素 |
| --- | --- | --- | --- |
| `::convolution(a, b)` | `int`、`unsigned`、`long long`、`unsigned long long` | $998244353$ | `[0, 法)` の `T` |
| `::convolution<Mod>(a, b)` | 同上 | 定数 `Mod`（$1\le$ `Mod` $\le2^{31}-1$） | 同上 |
| `::convolution<Mod>(std::move(a), std::move(b))` | `std::uint32_t` のみ。2 本とも右辺値 | 同上 | `std::uint32_t` |
| `::convolution(a, b)` | modint `Mint` | `Mint::mod()`（動的な modint は呼び出し時の値） | `Mint` |
| `::convolution<Mod>(a, b)` | 法が固定の modint | `Mod`（`Mint::mod()` と等しいときだけ呼べる） | `Mint` |
| `::convolution_mod(a, b, mod)` | 整数 4 型 | 実行時の `int mod`（$1\le$ `mod`） | `[0, mod)` の `T` |
| `::convolution_ll(a, b)` | `long long` のみ | なし | 厳密な値の `long long` |

## 仕様と制約

- 左辺値の `a`、`b` は `const&` で受け取り、変更しません。同じオブジェクトを 2 つ渡す `::convolution(a, a)` は、NTT を使う場合に、使う素数ごとに変換が 1 回減ります。
- 右辺値のオーバーロードは `std::vector<std::uint32_t>` を 2 本とも右辺値で渡したときだけ選ばれます。片方でも左辺値なら上の `const&` 版です。引数の意味、制約、計算量、例外は左辺値版と同じで、結果も変わりません。
- 右辺値版は、次の条件が全て成り立つときだけ入力の領域を再利用します。成り立たなければ、入力を変更せず左辺値版と同じ経路で計算します。ただし、どちらの場合も呼び出し後の入力の中身は仮定できません。
  - 法 `Mod` が素数で、$64\mid\mathrm{Mod}-1$、$\mathrm{Mod}<2^{30}$ で、`a`、`b` の長さがともに 64 以上。
  - 変換長 $z$ が直接 NTT の長さの上限以下で、`a.capacity()`、`b.capacity()` がともに $z$ 以上。
  - 実行 CPU が AVX2 に対応し、$z\ge128$ で、$z$ が 4 の冪。長い側の長さが $z/2$ 以下。
  - 短い側の長さが $z/16$ より大きく、出力長が $z/2$ を超える分が十分にある（偏った長さや、末尾を分離したほうが有利な長さは通常の経路に任せます）。
- 同じオブジェクトを 2 つ渡す `::convolution(std::move(a), std::move(a))` も使えます。
- 整数の入力は、負でも法以上でもかまいません。法で割った非負の余りとして扱います。modint の入力は `val()` を使います。
- 法 1 の結果は、長さ $n+m-1$ の全て 0 です。`::convolution<Mod>` の `Mod` が範囲外ならコンパイルエラー（`static_assert`）、`convolution_mod` の `mod < 1` は例外です。
- 整数型は `int`、`unsigned`、`long long`、`unsigned long long` を対象とします。他の整数型（`short` など）は対象外です。
- modint 型 `Mint` には、静的関数 `Mint::mod()`（`int`）、`val()`、静的関数 `Mint::raw(int)` が必要です。ACL の `static_modint` と `dynamic_modint` はそのまま使えます。
- 出力長 $n+m-1$ の上限は、基本は $2^{24}$ です。法がコンパイル時に分かる素数 $\mathrm{Mod}$ で、$\mathrm{Mod}-1$ を割り切る最大の 2 冪 $2^e$ が $2^{24}$ より大きいときだけ、$2^e$ まで使えます（`::convolution<Mod>` と法が固定の modint。$469762049$ は $e=26$）。`convolution_mod` と動的な modint は常に $2^{24}$ までです。`convolution_ll` も $2^{24}$ までです。
- `convolution_ll` は、出力の全ての係数が `long long` に収まることが条件です。小さい場合（短い側が 128 以下）の途中の積和は $2^{64}$ を法として計算するので、途中の値が範囲外でもかまいません。長い場合は 1〜3 素数の NTT と、必要なら CRT で復元します。条件を満たさないときは例外にならず、値は保証されません。引数は `std::vector<long long>` に限り、`std::vector<int>` は暗黙に変換されません。

| 場面 | 結果 |
| --- | --- |
| `convolution_mod` で `mod < 1` | `std::invalid_argument`（入力が空でも） |
| 出力長 $n+m-1$ が上限を超える（どちらかが空なら対象外） | `std::length_error` |

## 計算量と内部の使い分け

$n\ge m$ とします。空間は $O(n+m)$ です。次の順に条件を判定します（法は `Mod`、`mod`、`Mint::mod()` のいずれか）。

| 条件 | 方法 | 時間 |
| --- | --- | --- |
| 法が 1 | 全て 0 | $O(n+m)$ |
| $m=1$ | 定数倍 | $O(n)$ |
| $m\le32$（直接 NTT が使えるとき）、$m\le96$（使えないとき） | 愚直な積和。64 bit に収まる個数ごとに剰余 | $O(nm)$ |
| 直接 NTT が使える | 法そのものでの NTT | $O((n+m)\log(n+m))$ |
| それ以外 | 3 素数の NTT と CRT | $O((n+m)\log(n+m))$（補助素数での畳み込みを最大 3 回） |

- 直接 NTT が使えるのは、法がコンパイル時に分かる素数 $\mathrm{Mod}$ で、$64\mid\mathrm{Mod}-1$ かつ出力長が $2^e$ 以下のときです。$998244353$ なら $e=23$ です。法が実行時に $998244353$ になる `convolution_mod` や動的な modint も、この経路を使います。$10^9+7$ や素数でない法では直接 NTT が使えず、上の愚直な経路に当たらなければ 3 素数の経路です。
- 3 素数の経路は、$469762049$、$754974721$、$167772161$ で畳み込み、法に戻します。まず入力を法で正規化し、その最大値 $A$、$B$ と短い側の長さ $m$ を求めます。各係数の真の値は $mAB$ 以下なので、これが素数の積に収まる最小個数（0〜3 個）だけ使います。どちらかが全て 0 なら、変換せずに全て 0 を返します。法が $2^{31}-1$ 以下で $m\le2^{23}$ なら、3 個で必ず足ります（$469762049\cdot754974721\cdot167772161>2^{23}(2^{31}-1)^2$）。
- 長さが大きく違うときは、短い側の変換を使い回して長い側を分割し、$O(n\log m)$ 程度になります。$m$ の境界（32 と 96）は速度調整用の値で、変わることがあります。
- `convolution_ll` は、$m\le128$ なら愚直な $O(nm)$ です。どちらかが全て 0 なら全て 0 を返します。それ以外では、$\lVert a\rVert_1\lVert b\rVert_\infty$ と $\lVert a\rVert_\infty\lVert b\rVert_1$ の小さい方（係数の絶対値の上界）から、3 素数のうち使う個数（1〜3 個）を決め、NTT と必要なら CRT で復元します。時間は $O((n+m)\log(n+m))$ です。係数が小さいほど速くなります。
- 使う素数の積を $M$ とします。`a` と `b` の非零項の符号が、それぞれの列内で一定なら、積の符号が分かります。この場合は上界が $M$ 未満なら復元できます。符号が分からない場合は、従来通り上界が $M/2$ 以下になるまで素数を増やします。ただし素数は 3 個で打ち切ります。符号が分からず、上界の見積もりが 3 素数の積の半分より大きくなっても、最終的な係数が `long long` に収まるという前提のもとで、3 素数から厳密に復元できます。

## AVX2

x86-64 の GCC / Clang では、実行時に CPU が AVX2 に対応していれば、長さ 16 以上の変換に AVX2 を自動で使います。対象は、変換に使う素数が $2^{30}$ 未満のときです。3 素数の経路は全て該当し、直接 NTT は $\mathrm{Mod}<2^{30}$ のときです。コンパイルオプションは要りません。

長い側を分割しない場合に、使う素数が $2^{30}$ 未満で実際の変換長が 128 以上なら、変換を 4 分割し、下位 3 段を 8 項の直接積に置き換える最適化も入ります。答えは変わりません。

入力の上半分が零で、変換長が 4 の冪のときは、先頭の 3 段をまとめて処理します。入力が `std::uint32_t` で長さがちょうど変換長の半分のときは、変換長が 4 の冪でなく 4 分割になる場合も含め、初段が入力を直接読み、正規化とコピーを省きます。右辺も、左辺と長さが等しければ直接読みます。

この変換の根と Shoup 乗算の商の表は、正変換と逆変換で共用します。表の拡張では、根と商を整数演算で 4 組ずつ同時に作ります。変換長 $2^{20}$ までは、法とスレッドごとに最大約 512 KiB を保持して再利用します。それより長い変換では、毎回作ります。初段では不要な縮約を省き、8 項の直接積も命令数を減らしています。結果、公開 API、対応範囲、計算量は変わりません。

32 bit 整数（`int`、`unsigned`）の入力を使う素数で正規化する処理にも AVX2 を使います。ただし、長い側を分割する経路では使いません。

3 素数を全て使うときの CRT 復元にも AVX2 を使います。対象は、法がコンパイル時に決まり（`::convolution<Mod>` と法が固定の modint）、$469762049\le\mathrm{Mod}<2^{30}$ のときだけです。実行時にのみ分かる法（`convolution_mod` や動的な modint）は、この復元には使いません。

無効にするには、`#include` より前に `#define CONVOLUTION_PORTABLE` を書くか、`-DCONVOLUTION_PORTABLE` を付けます。この指定は、同じ NTT を使う [LinearRecurrence](LinearRecurrence.hpp.html) の変換にも効きます。答えは同じで、変わるのは速度だけです。翻訳単位が複数あるときは、全てで同じ指定にします。それ以外の環境では最初から使いません。

## 注意点

- ACL の `<atcoder/convolution>` も使うときは、`::convolution`、`::convolution_ll` と `::` を付けて呼びます。付けないと、ACL の固定 modint（`atcoder::modint998244353` など）の `std::vector` を渡す呼び出しでは、引数依存の名前探索（ADL）で ACL の `convolution` も候補に入ります。`using namespace atcoder;` の下では、整数の列でも同名の関数が候補に入ります。どちらも、曖昧になるか ACL 側が選ばれます。
- `::convolution<Mod>` に法が固定の modint を渡すときは、`Mod` が `Mint::mod()` と一致している必要があります。一致しなければコンパイルエラーです。動的な modint では `Mod` を指定せず、`::convolution(a, b)` を使います。
- 動的な modint は、`set_mod` を呼んでから値と `std::vector` を作ります。法を変えるときは、`std::vector` も新しい法で作り直します。
- `convolution_ll` で桁ごとに分けた大きな整数の積を求めるときは、各係数の上界を見積もります。$10^6$ 進の桁なら、項数が $3\times10^5$ 程度でも係数は `long long` に収まります。各数の桁の符号を一定にしておけば（符号は先頭の桁でなく全ての桁に付ける）、積の符号が既知なので、この大きさなら 2 素数で復元できます。

## 検証

NTT 本体は内部ヘッダ `Math/detail/ntt.hpp` にあります。`tests/verify/convolution/` には、次の問題を解く検証コードがあります。

- [Library Checker: convolution_mod](https://judge.yosupo.jp/problem/convolution_mod): `std::vector<unsigned>` を、あらかじめ変換長以上の容量を `reserve` してから読み込み、右辺値の `::convolution(std::move(a), std::move(b))` で掛けます。入出力は `FastIO` です（`convolution_mod.test.cpp`）。
- [Library Checker: convolution_mod_1000000007](https://judge.yosupo.jp/problem/convolution_mod_1000000007): `std::vector<unsigned>` の `::convolution<1000000007>(a, b)` です。入出力は `FastIO` です（`convolution_mod_1000000007.test.cpp`）。
- [Library Checker: multiplication_of_big_integers](https://judge.yosupo.jp/problem/multiplication_of_big_integers): $10^6$ 進の符号付きの桁に分けて `::convolution_ll` で掛け、繰り上げます。各数の桁の符号は一定で、2 素数で足ります（`multiplication_of_big_integers.test.cpp`）。

`tests/convolution.cpp` は、128 bit 整数による愚直な計算と比べます。長さは 0 から数百までの境界付近に加え、8192、16384、$2^{15}+1$ も含みます。`unsigned` の入力は、変換長が 4 の冪の場合と 4 の冪でない場合の両方で、32 bit 全域の値を初段が直接読む長さも確かめます。法は $1$、$2$、$257$、$10^4$、$998244353$、$10^9+7$、$2^{31}-1$、$1073741825$、$1811939329$ などです。整数 4 型、ACL の固定・動的 modint（固定の $998244353$ は ACL の結果とも比較）、`convolution_mod` の不正な法、`convolution_ll` の `LLONG_MIN` と `LLONG_MAX` を含む入力や、符号が既知の係数がちょうど素数の積に達する境界も確かめます。`std::uint32_t` を右辺値で渡す版は、`reserve` 済みの入力と自己積について、法 $998244353$、$167772161$、$10^9+7$ で愚直な計算と比べます。回帰テストの CI 用スクリプトは、通常の設定（GCC、UBSan 付き）と `-DCONVOLUTION_PORTABLE`（Clang）の両方でビルドして実行する構成です。
