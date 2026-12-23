---
title: Sparse Doubling
documentation_of: //Algorithm/SparseDoubling.hpp
---

## 概要

状態が整数の連続範囲に収まらない（`std::string`、`std::pair`、$10^{18}$ 規模の整数など）場合の遅延ダブリングです。次の状態を返す関数を渡すと、問い合わせでたどった状態と段だけを記憶し（ハッシュ表は状態から ID を引くためで、各段は状態ごとの配列に持ちます）、$k$ 回移動した先と、通った状態の値の積を求めます。

- 状態が $0..N-1$ の整数なら、`Doubling`（全体を前計算）または `LazyDoubling`（範囲検査と終端 $-1$ つき）の方が簡単で高速です。
- 状態が整数以外、または範囲が巨大で、実際にたどる異なる状態が少ないときに `SparseDoubling` を使います。

## 使用例

```cpp
#include <iostream>
#include "Algorithm/SparseDoubling.hpp"

constexpr auto add = [](int a, int b) { return a + b; };
constexpr auto zero = [] { return 0; };

int main() {
    SparseDoubling<long long> db([](long long x) { return x / 2; });
    std::cout << db.to(1000000000000000000LL, 1000000) << "\n";   // 0

    SparseDoubling<long long, int, add, zero> agg(
        [](long long x) { return x / 2; },             // 次の状態
        [](long long x) { return int(x % 2); });       // その状態の値
    auto [dest, bits] = agg.jump(15, 4);               // 15, 7, 3, 1 の値の和
    std::cout << dest << " " << bits << "\n";          // 0 4
}
```

出力は `0`、`0 4` の順です。

## 構築

```cpp
template<class State, class S = void, auto op = nullptr, auto e = nullptr,
         class Hash = std::hash<State>>
class SparseDoubling;

explicit SparseDoubling(std::function<State(const State&)> next);        // S = void
SparseDoubling(std::function<State(const State&)> next,
               std::function<S(const State&)> value);                    // S != void
```

- `State` はコピー、`==`、`Hash` によるハッシュができる型です。`std::pair` などは `Hash` を自分で指定してください。
- `next(v)` と `value(v)` は決定的で、実行中に結果が変わらないものにしてください。コピーを保持するので、参照キャプチャした変数は生存期間に注意します。
- どちらかが空の `std::function` なら `std::invalid_argument` です。`S = void` で値関数を渡す、`S != void` で渡さない、は静的に拒否されます。
- 終端を表したい場合は「次も自分自身で、値が `e()` の状態」（例: $-1$）を自分で用意してください。この型に特別な終端はありません。
- 値の型 `S` は既定構築できなくても構いません。

## 操作

| 操作 | 意味 |
| --- | --- |
| `next_vertex(v)` | 直後の状態 |
| `to(v,k)` | $k$ 回移動した先 |
| `jump(v,k)` | モノイド版は `pair(移動先, 積)`、そうでなければ移動先 |
| `prod(v,k)` | 通った最初の $k$ 状態（$v$ を含み移動先を含まない）の積（モノイド版） |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積（モノイド版） |
| `cached_states(b)` | 第 $b$ 段（$0\le b<64$）の記憶件数。範囲外は `std::out_of_range` |
| `cached_entries()` | 全段の記憶件数の合計 |
| `clear_cache()` | 記憶をすべて破棄する（関数は保持される） |

- 回数 $k$ は `uint64_t` で、$2^{64}-1$ まで使えます。上限指定はありません。
- 積は訪問順に `op(左, 右)` で結合します。非可換でも順序は保たれ、0 回の積は `e()` です。$l>r$ は `std::invalid_argument` です。
- 頂点の範囲検査はありません。`next` が返す状態はそのまま使われます。

## 注意点

- 記憶は `const` の問い合わせでも更新されます。複数スレッドから同時に呼ぶ場合は外部で排他してください。遷移関数や値関数から同じオブジェクトに再入しないでください。
- 内部では、出会った状態に連番の ID を振り、状態ごとに第 0 段から順に段の表を持ちます。ハッシュ表を引くのは、問い合わせの始点と、第 0 段を作るときの遷移先です。遷移先が登録済みでも検索は行います。段ごとにハッシュを引くことはなく、たどる間は ID で配列を直接参照します。
- 状態の ID 登録と、計算済みの組の数は別物です。ある状態の遷移先は第 0 段を作るときに登録されますが、その遷移先自身の段はまだ 1 つも計算されていないことがあります。`cached_states(b)`, `cached_entries()` が数えるのは計算済みの (状態, 段) の組で、登録済みの状態数ではありません。
- 計算の単位は (状態, 段) の組です。ある状態の第 $b$ 段を作るには、同じ状態の第 $0,\dots,b-1$ 段も必要で、第 $b$ 段は第 $b-1$ 段の 2 つの値から作ります。$M$ に比例するのは新しく計算する分だけで、既に記憶した組の参照は $\operatorname{popcount}(k)$ 回です。$M$ は新規の状態数とは別で、1 つの状態から段ごとに最大 64 組が作られます。
- 回数 $0$ の問い合わせは、遷移関数も値関数も呼ばず、何も記憶しません。
- $x\mapsto x/2$ のように、少ない回数で 1 つの状態へ合流する関数では、$k$ が大きくても通る異なる状態が少ないので $M$ は小さくなります。逆に $x\mapsto x+1$ のように異なる状態が増え続ける関数では、$M$ が $k$ に応じて大きくなります。この場合は式で直接求めるなど別の方法を考えてください。$M$ の具体的な件数は測定していません。実際の件数は `cached_entries()` で確認できます。
- 一度記憶した組は再利用されるため、同じ周辺の状態への問い合わせを繰り返すと $M$ は小さくなります。
- `S` が `long long` などの符号付き整数の加算では、積の個数が最大 $2^{64}-1$ になるため、値次第で符号付きオーバーフロー（未定義動作）が起こりえます。`unsigned` 型の加算は数学上の和ではなく $2^w$ を法とする剰余です。

## 計算量

構築は状態空間に依存せず $O(1)$ です。問い合わせ 1 回の時間は、配列やハッシュ表の再確保・rehash があるため平均償却時間で、新規に記憶された (状態, 段) の組の数を $M$ として $O(M+1+\operatorname{popcount}(k))$、空間は登録された状態数と計算済みの組の総数に比例します。区間 $[l,r)$ の `prod` では $k$ の代わりに $\operatorname{popcount}(l)+\operatorname{popcount}(r-l)$ を使います。ここで $M$ は、その問い合わせで新しく計算された組の数で、新しく登録された状態の分のハッシュ操作も含めて定数倍で扱います。遷移関数、値関数、`op`、コピー、ハッシュは定数時間とします。最悪でも対数時間になるわけではありません。
