---
title: Lazy Doubling
documentation_of: //Algorithm/LazyDoubling.hpp
---

## 概要

状態が $0,\dots,N-1$ の整数で、次の状態を関数で与えられるときの遅延ダブリングです。問い合わせで実際にたどった (頂点, 段) の組だけを計算・記憶します。$N$ が $10^9$ のように大きくても、構築時には遷移関数を一度も呼びません。$-1$ は終端（吸収状態）です。

- 頂点が配列に収まり、全頂点・多数の問い合わせがある: `Doubling`（高速で、`get_path` や二分探索もある）
- 頂点が整数で、触れる頂点が少ない・$N$ が巨大: `LazyDoubling`
- 状態が整数でない、または範囲が決まらない: `SparseDoubling`

内部は `SparseDoubling<int, ...>` に、範囲検査と終端処理を加えたものです。`SparseDoubling` は状態に ID を振って段の表を ID で引くので、段ごとにハッシュを引くことはありません（ハッシュを引くのは、始点と、第 0 段を作るときの遷移先の登録だけです）。

## 使用例

```cpp
#include <iostream>
#include "Algorithm/LazyDoubling.hpp"

constexpr auto add = [](int x, int y) { return x + y; };
constexpr auto zero = [] { return 0; };

int main() {
    const LazyDoubling<> db(1000000000, [](int v) { return v / 2; });
    std::cout << db.to(123456, UINT64_MAX) << "\n";      // 0

    LazyDoubling<int, add, zero> agg({1, 2, -1}, {10, 20, 30});  // 0 -> 1 -> 2 -> 終端
    auto [v, sum] = agg.jump(0, 5);
    std::cout << v << " " << sum << "\n";                // -1 60
    std::cout << agg.prod(0, 1, 3) << "\n";              // 50（頂点 1, 2 の値）
}
```

出力は `0`、`-1 60`、`50` の順です。頂点の次の値や内容を後から書き換えたい場合は、[DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) を使います。

## 構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
class LazyDoubling;

// 関数版
LazyDoubling(int n, std::function<int(int)> f);
LazyDoubling(int n, std::function<int(int)> f, std::function<S(int)> value);  // モノイド版
// 配列版
explicit LazyDoubling(const std::vector<int>& P);
LazyDoubling(const std::vector<int>& P, const std::vector<S>& V);            // モノイド版
```

- `f(v)` は頂点 $v$ の次の頂点で、$-1$ または $0\le f(v)<n$ を返します。決定的で、実行中に変わらない関数にしてください。コピーを保持するので、参照キャプチャした変数は生存期間に注意します。
- `value(v)` は頂点 $v$ の値です。終端 $-1$ では呼ばれず、値は `e()` として扱われます。`S` は既定構築できなくても構いません。
- 配列版は `P` と `V` をコピーし、構築時に $P$ の範囲を検査します（`std::invalid_argument`）。`V.size() != P.size()` も `std::invalid_argument` です。
- 関数版は構築時に検査せず、遷移先が範囲外（$-1$ 未満または $n$ 以上）だと、その頂点に到達した問い合わせで `std::out_of_range` が投げられます。$n<0$ や空の関数も `std::invalid_argument` です。

## 操作

| 操作 | 意味 |
| --- | --- |
| `size()` | 頂点数 $n$ |
| `next_vertex(v)` | 1 回移動した先 |
| `to(v,k)` | $k$ 回移動した先 |
| `jump(v,k)` | モノイド版は `pair(移動先, 積)`、そうでなければ移動先 |
| `prod(v,k)` | 通った最初の $k$ 頂点の積（モノイド版） |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積（モノイド版） |
| `cached_states(b)`, `cached_entries()` | 第 $b$ 段・全段の記憶済みの件数 |
| `clear_cache()` | 記憶をすべて破棄する（遷移関数は変わらない） |

- 始点 $v$ は $-1$ または $0\le v<n$（範囲外は `std::out_of_range`）。$-1$ は有効な吸収状態で、空グラフ（$n=0$）にも問い合わせられます。$-1$ からは $-1$ のままで、積は `e()` です。`f` や `value` は $-1$ に対して呼ばれません。
- 回数 $k$ は `uint64_t` で、$2^{64}-1$ まで使えます。`Doubling` のような上限や `reserve` はありません。符号付きの負数を渡すと大きな値に変換されるので、呼ぶ前に非負を確認してください。
- $l>r$ は `std::invalid_argument` です。
- `Doubling` にある `get_path`, `to_all`, 述語探索はありません。

## 注意点

- 記憶は `const` の問い合わせでも更新されます。複数スレッドから同時に呼ぶ場合は外部で排他してください。
- 遷移関数や値関数から同じオブジェクトに再入しないでください。
- 終端 $-1$ も内部では 1 つの状態として登録・記憶されます。たとえば頂点 0 だけで、0 の次が $-1$ の関数に `to(0, UINT64_MAX)` を呼ぶと、第 0 段の記憶は頂点 0 と $-1$ の 2 件、第 63 段は 1 件です（`tests/doubling_static_fast.cpp`）。
- 状態の ID 登録と、計算済みの組の数は別物です。`cached_states(b)`, `cached_entries()` が数えるのは計算済みの (頂点, 段) の組です。
- テスト（`tests/doubling.cpp`）では、すべての頂点が自己ループの関数で `to(2, UINT64_MAX)` を 1 回呼ぶと、関数の呼び出しは 1 回、記憶は 64 件（各段 1 件）です。
- 記憶の単位は (頂点, 段) の組です。ある頂点の第 $b$ 段の値は、第 $b-1$ 段の 2 つの値から作ります。新しい頂点を多数通る問い合わせ、たとえば相異なる $10^6$ 個の頂点を通る長さ $10^6$ のパスの先頭から $k=10^6$ を求めると、通る頂点の数に応じた関数呼び出しと記憶が必要です。`v / 2` や固定点・短いサイクルに合流する関数のように、異なる状態が少ないと効果的です。一度記憶された組は再利用されます。
- 新たに記憶される状態の数と新規の組の数は一致しません。`f` と `value` は、第 0 段の組が新しく作られるとき（新しい頂点につき 1 回ずつ）だけ呼ばれますが、1 つの状態から段ごとに最大 64 個の組が作られうるので、組の数は状態の数より多くなりえます。上のテストの例では、関数呼び出し 1 回に対して記憶は 64 組です。
- `value` を使うモノイド版では、積の個数が最大 $2^{64}-1$ 個になります。`long long` の加算は値次第で符号付きオーバーフロー（未定義動作）になりえます。`unsigned` 型の加算は数学上の和ではなく $2^w$ を法とする剰余です。

## 計算量

配列版の構築は $O(N)$ 時間・空間、関数版の構築は $N$ に依存しません。問い合わせ 1 回の時間は、その問い合わせで新たに記憶された (頂点, 段) の組の数を $M$ として $O(M+1+\operatorname{popcount}(k))$、空間は登録された状態数と記憶された組の総数に比例します。ハッシュ表の再確保や rehash があるため、いずれも平均償却時間です。区間 $[l,r)$ の `prod(v,l,r)` では $\operatorname{popcount}(k)$ の部分が $\operatorname{popcount}(l)+\operatorname{popcount}(r-l)$ になります。遷移関数、値関数、`op`、コピーは定数時間とします。$M$ は新規の状態数とは別で、1 つの状態から最大 64 組が作られます。
