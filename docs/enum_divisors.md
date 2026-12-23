---
title: enum_divisors
documentation_of: //Math/enum_divisors.hpp
---

## 概要

正整数の正の約数をすべて、昇順で返します。重複はなく、ソートは不要です。前計算なしで、単発の整数（64 bit まで）を扱えます。上限以下の多数の整数には [osa_k](osa_k.hpp.html) の `enum_divisors` も使えます。こちらも昇順です。

| 関数 | 内容 |
| --- | --- |
| `enum_divisors(N)` | 約数の昇順列を新しい `std::vector` で返す |
| `enum_divisors_into(N, out)` | 約数の昇順列を `out` に上書きする。戻り値は `void` |

多数の整数を続けて処理するときは、`enum_divisors_into` に同じ `out` を渡し続けると、容量が足りる限り出力用の再確保を省けます。

## 使用例

```cpp
#include <cassert>
#include <vector>
#include "Math/enum_divisors.hpp"

int main() {
    // 昇順で返る
    const auto divisors = enum_divisors(12);
    assert(divisors == std::vector<int>({1, 2, 3, 4, 6, 12}));

    // 平方根は一度だけ入る
    assert(enum_divisors(36) == std::vector<int>({1, 2, 3, 4, 6, 9, 12, 18, 36}));
    assert(enum_divisors(1) == std::vector<int>({1}));
    assert(enum_divisors(0).empty());

    // 64 bit の合成数も分解して列挙できる
    const long long p = 1000000007, q = 1000000009;
    assert(enum_divisors(p * q) == std::vector<long long>({1, p, q, p * q}));

    // 旧版の「小さい約数、続けてその補約数」の順は、両端から交互に取れば得られる
    std::vector<int> old_order;
    const auto d = enum_divisors(36);
    for (int i = 0, j = int(d.size()) - 1; i <= j; ++i, --j) {
        old_order.push_back(d[i]);
        if (i != j) old_order.push_back(d[j]);
    }
    assert(old_order == std::vector<int>({1, 36, 2, 18, 3, 12, 4, 9, 6}));
}
```

同じ `std::vector` を使い回す例です。毎回、前の内容は上書きされます。

```cpp
#include <cassert>
#include <vector>
#include "Math/enum_divisors.hpp"

int main() {
    std::vector<int> d;
    d.reserve(16);  // 約数が 16 個以下の整数なら、出力用の再確保は起きない

    enum_divisors_into(12, d);
    assert(d == std::vector<int>({1, 2, 3, 4, 6, 12}));

    enum_divisors_into(36, d);  // 前の内容は消える
    assert(d == std::vector<int>({1, 2, 3, 4, 6, 9, 12, 18, 36}));

    enum_divisors_into(1, d);
    assert(d == std::vector<int>({1}));

    enum_divisors_into(0, d);  // 非正値では空になる
    assert(d.empty());
}
```

## 仕様

```cpp
template<typename T>
std::vector<T> enum_divisors(T N);

template<typename T>
void enum_divisors_into(T N, std::vector<T>& out);
```

`enum_divisors` は $N$ の正の約数を昇順に並べて返します。$N=1$ なら `{1}`、$N\le0$ なら空です。`T` は 64 bit 以下の整数型を想定します。約数は `T` に収まる必要があります。

`enum_divisors_into` は同じ結果を `out` に書き込みます。`out` の元の内容は捨てられ、$N=1$ なら `{1}`、$N\le0$ なら空になります。`out.capacity()` が $\tau(N)$ 以上なら、`out` の再確保は起こりません。足りなければ通常の `std::vector` と同様に確保し直します。テンプレート引数 `T` は `N` と `out` の両方から推論されるため、`N` の型と `out` の要素型は一致させてください。一致しないと推論に失敗します（例: `int` の `N` に `std::vector<long long>` は渡せません）。

時間は素因数分解と列挙の和です。素因数分解は [共通実装](detail/factorization.hpp.html) による単発用の高速な方式です。分解後の列挙は $O(\tau(N))$ 時間です。$\tau(N)$ は正の約数の個数です。

出力のほかに作業用の配列を使います。要素数は最大 $\lfloor\tau(N)/2\rfloor$ です。これは `out` の再利用とは別で、`enum_divisors_into` でも必要です。$\lfloor\tau(N)/2\rfloor$ が `sizeof(T)` $\le4$ なら 512 以下、それ以外なら 256 以下のときは固定長の配列で足り、動的確保しません。超えるときだけ動的確保が 1 本入ります。約数が少ないときは、そもそも作業用の配列を使いません。

## アルゴリズム

素因数を小さい順に取り込み、これまでの約数の昇順列と、その素数冪倍の列をマージして昇順を保ちます。除算を使わず、列の対称性を使って両端から同時に決めます。マージする片方の列の長さが 128 以上 2048 未満なら 2 区間、2048 以上なら 4 区間に分け、同じループ内で同時にマージします。長さが 128 未満なら分割しません。詳細は [約数列の組み立て](detail/divisors.hpp.html) を参照してください。素因数分解の計算量と注意点は [素因数分解の共通実装](detail/factorization.hpp.html) を参照してください。
