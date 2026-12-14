---
title: RollingHashContext
documentation_of: //String/detail/rolling_hash_core.hpp
---

一次元の各ハッシュが使う基数と累乗表を管理します。`RollingHash`、`DynamicRollingHash`、`DequeRollingHash`、`EditableRollingHash` が内部で持ち、通常は何も指定しなくても既定のランダム基数が使われます。

| 目的 | 使い方 |
| --- | --- |
| 普通に使う | 何も渡さない（既定の基数と表を共有） |
| 異なる種類のハッシュどうしを比較する | 同じ `ctx` をコピーして全部に渡す |
| 実行ごとに同じ基数で再現する | `RollingHashContext<K>::from_seed(seed)` |
| 基数を自分で決める | `RollingHashContext<K>(base)` |
| 事前に表を作って途中の延長を避ける | `prepare(n)` |

二次元用の `RollingHash2DContext` は [RollingHash2D](https://mkr33m.github.io/mkreem_library/String/RollingHash2D.hpp.html) を参照してください。

## 使用例

```cpp
#include "String/RollingHash.hpp"
#include "String/DynamicRollingHash.hpp"
#include <cassert>
#include <stdexcept>

int main() {
    auto ctx = RollingHashContext<2>::from_seed(42);
    ctx.prepare(100);
    DoubleRollingHash a("aba", ctx);
    DoubleDynamicRollingHash b("abc", ctx);
    b.set(2, 'a');                           // b は "aba"
    assert(a.value() == b.value());          // 同じ基数なので種類が違っても比較できる

    RollingHashContext<> fixed(1000000007);
    assert(RollingHash("AB", fixed).all_hash() == 65ULL * fixed.base() + 66);  // 'A'=65, 'B'=66

    RollingHashContext<> other(1000000009);
    RollingHash x("abc", fixed), y("abc", other);
    assert(x.value() != y.value());          // 基数が違うと値も違う
    bool rejected = false;
    try {
        x.equal(y, 0, 3, 0, 3);              // 基数の違う区間比較は例外
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}
```

## 操作早見表

| 操作 | 戻り値・効果 |
| --- | --- |
| `RollingHashContext<K>()` | 本数 $K$ の既定基数と表を利用。既定は 1 本 |
| `RollingHashContext<K>(base)` | 1 本は `unsigned long long`、複数はその `std::array` で指定 |
| `RollingHashContext<K>::from_seed(seed)` | 同じシードから同じ基数を持つ新しい表を構築 |
| `base()`、`inverse_base()` | 基数 $B$、逆元 $B^{-1}$ |
| `prepare(n,reverse=true)` | $n$ 乗までの累乗表を延長。真なら逆累乗表も延長 |
| `power(e)`、`inverse_power(e)` | $B^e$、$B^{-e}$。非負の指数を指定 |
| `powers()`、`inverse_powers()` | 用意済みの表への読み取り専用参照 |

## 制約・計算量

法 $P=2^{61}-1$ に対して基数は $256$ 以上 $P-2$ 以下、同じ配列内では相異なる値を指定します。無効な基数や異なる基数を混ぜた一次元の区間比較・合成は `std::invalid_argument` になります。`BasicHashValue<K,T>` はハッシュ、長さ、基数をすべて比較します。単一の文字列用の型名は `HashValue` です。生のハッシュ同士にはこの検査がありません。

既定の表は同じ本数・同一スレッドで翻訳単位をまたいで共有します。`thread_local` なので、スレッドごとに別の表です（基数は同じ乱数シードから作られます）。明示的に作った表はコンテキストのコピー間で共有します。同じシードで新たに作ると基数は一致し、表は別々です。累乗表はロックなしの `std::vector` で、表を伸ばす操作と別スレッドでの同じ表の利用には同期が必要です。スレッドをまたいで使うときは、明示的に作った同じ `ctx` を全員に渡し、必要な長さの `prepare(n)` を並行処理の前に済ませてください。並行中は別のオブジェクトからその表を伸ばさないでください。二次元でも同様です。延長で要素へのポインタは無効になる場合があります。

長さ $n$ までの表は片方向あたり $8K(n+1)$ バイト分の値を使います。伸ばした分を $d$ とすると準備は償却 $O(K(d+1))$、用意済みの累乗取得は $O(K)$ です。表外の指数は二分累乗で $O(K\log(e+2))$ です。積は 128 bit 整数があれば上位と下位を 61 bit で畳み込みます。非対応環境または `MKREEM_ROLLING_HASH_PORTABLE` 定義時は分割乗算を使います。

整数列は 64 bit 以下の整数型を使います。`char` はバイト、他の 32 bit 以下の値は符号なし 32 bit 値に 1 を加え、64 bit の値は基数ごとに SplitMix64 で混ぜてから 61 bit に収めます。差が $P$ の倍数でも必ず衝突することはありません。異なる値でも偶然の衝突はあり得ます。
