---
title: RollingHash
documentation_of: //String/RollingHash.hpp
---

部分文字列の一致・回文・LCP・辞書順比較を何度も行うときは `RollingHash` を使います。末尾への追記・削除にも対応します。列そのものは変えず、ハッシュだけで区間を比較します。

## 目的別の選択

| やりたいこと | 使うもの |
| --- | --- |
| 固定した文字列の区間比較・回文・検索 | `RollingHash` |
| 回文判定が不要でハッシュ表を小さくしたい | `ForwardRollingHash`（表のみ半分） |
| 衝突の確率を下げたい | `DoubleRollingHash`、`TripleRollingHash` |
| `int` や `long long` などの列 | `SequenceRollingHash<T,K>` |
| 長さ一定で 1 点ずつ書き換える | `DynamicRollingHash` |
| 先頭・末尾を出し入れする窓 | `DequeRollingHash` |
| 途中の挿入・削除・区間反転・区間代入 | `EditableRollingHash` |
| 二次元の長方形 | `RollingHash2D`、`DynamicRollingHash2D` |
| 基数や累乗表を共有・固定する | `RollingHashContext` |

## 使用例

```cpp
#include "String/RollingHash.hpp"
#include <cassert>

int main() {
    RollingHash a("abacaba"), b("abacus");
    assert(a.LCP(b, 0, 7, 0, 6) == 4);       // "abac" で 4
    assert(a.lcs(3, 7) == 3);                // [0,3)="aba" と [0,7) の共通接尾辞 "aba" で 3
    assert(a.is_palindrome(0, 7));           // "abacaba" は回文
    assert(a.find_all("aba") == std::vector<int>({0, 4}));
    a.rebuild("x");                          // "abacabax"
    assert(a.get_rev(0, 2) == RollingHash::hash_of("xa"));       // 反転後 "xabacaba" の先頭 2 文字
    assert(a.get_reversed(0, 2) == RollingHash::hash_of("ba"));  // 元の "ab" を反転
    a.pop_back();                            // "abacaba" に戻る
    auto ab = a.value(0, 2);
    assert(a.repeat(ab, 3) == a.value_of("ababab"));
    assert(a.replace(2, 5, ab) == a.value_of("ababba"));         // "aca" を "ab" に
    assert(a.rotate_hash(2) == a.value_of("acabaab"));           // 2 個左巡回
    SequenceRollingHash<int> seq({-1, 2, -1, 2});
    assert(seq.equal(0, 2, 2, 4));
}
```

## 区間と比較

区間は $0 \le l \le r \le n$ の半開区間です。`get` などの戻り値は単一なら `unsigned long long`、多重なら `std::array<unsigned long long, K>` です。空区間のハッシュは $0$ です。範囲外の区間や添字は `assert` で検査するだけなので、`NDEBUG` を付けた提出では未定義動作になります。基数の異なる列どうしの比較・合成だけは `std::invalid_argument` を投げます。

| 操作 | 戻り値・効果 |
| --- | --- |
| `size()`、`empty()` | 長さ、空かどうか |
| `at(i)`、`operator[](i)` | 元の要素。$0 \le i < n$ |
| `get(l,r)`、`all_hash()` | 区間、全体のハッシュ |
| `prefix(k)`、`suffix(k)` | 先頭、末尾から $k$ 要素のハッシュ |
| `get_reversed(l,r)` | **元の列**の区間を反転したハッシュ |
| `get_rev(l,r)` | **反転後の列**の区間。`get_reversed(n-r,n-l)` と同じ |
| `is_palindrome(l,r)` | 区間が回文か。空区間でも真 |
| `value(l,r)`、`value()` | 区間、全体の長さ・基数付きハッシュ |
| `equal(b,l,r,s,t)` | 自分の $[l,r)$ と `b` の $[s,t)$ が同じ長さで同じハッシュか |
| `lcp(b,l,r,s,t)`、`LCP(b,l,r,s,t)` | 最長共通接頭辞の長さ |
| `lcs(b,l,r,s,t)` | 最長共通接尾辞の長さ |
| `compare(b,l,r,s,t)`、`less(b,l,r,s,t)` | 辞書順の比較結果 $-1,0,1$、自分の区間が小さいか |

小文字の比較関数は `b` を省略すると同じ列の二つの区間を比較します。`lcp(i,j)` は位置 $i,j$ から末尾まで、`lcs(i,j)` は先頭から位置 $i,j$ の直前までが対象です。バイトは符号なし、整数列は元の型の順序で比較します。

## 追記と検索

| 操作 | 戻り値・効果 |
| --- | --- |
| `RollingHash()`、`RollingHash(s,ctx)` | 空列、または `s` から構築。`ctx` は省略可能 |
| `reserve(n)` | 要素数 $n$ までの領域と累乗を用意。列の長さは不変 |
| `push_back(x)`、`pop_back()` | 末尾に追加、末尾から削除。削除は非空時のみ |
| `append(s)`、`rebuild(s)` | 末尾に追記。旧 API の `rebuild` は `RollingHash` で `const std::string&` を取る |
| `clear()` | 空にして確保済み領域を再利用 |
| `find(p,start=0)` | `start` 以上の最初の一致位置。なければ $-1$ |
| `find_all(p)` | 一致開始位置を昇順に並べた `std::vector<int>` |
| `contains(p)`、`count(p)` | 出現するか、重なりを含めた出現回数 |

`s` は文字列なら `std::string_view`、整数列なら `const std::vector<T>&` です。長さは `INT_MAX` 以下とします。検索の `p` は入力列、同じ型のハッシュ列、または `value` の結果です。`start` は $0$ から $n$ まで指定できます。空パターンは末尾を含む全境界に一致します。

## ハッシュの合成

次の操作は列を変更しません。`a,b,x,y` は `value` で得た `HashValue` 型で、`hash`、`len`、`base` を持ちます。型と基数を揃えてください。

| 操作 | 戻り値・条件 |
| --- | --- |
| `RollingHash::mul(x,y)` | 生の値 $0 \le x,y < P$ の積を法 $P$ で返す |
| `RollingHash::hash_of(s,ctx)` | 列を保持せず生の値を計算。既定は共通基数 |
| `value_of(s)` | このインスタンスの基数で長さ付きの値を計算 |
| `connect(h1,h2,back_len)` | 生の値の連結。後半の非負の長さは自分の長さを超えてもよい |
| `concat(a,b)` | `a` の後ろに `b` を連結した長さ付きの値 |
| `repeat(a,k)` | 非負の整数 $k$ 回繰り返した値。$k=0$ なら空 |
| `remove_prefix(a,x)`、`remove_suffix(a,x)` | 既知の接頭辞・接尾辞 `x` を取り除く。一致の確認は行わない |
| `replace(a,pos,x,y)` | 位置 `pos` からの既知の `x` を同じ長さの `y` に置換 |
| `replace(l,r,b)` | 自分の区間を任意長の `b` に置換した全体の値 |
| `rotate_hash(k)`、`rotate_hash(l,r,k)` | 全体、または指定した区間だけを $k$ 個左巡回した値。負なら右巡回 |

`len` は `unsigned long long` です。連結・反復で長さが収まらない場合は `std::length_error` を投げます。先頭のゼロバイトは生の値に寄与しないため、長さの異なる列を比較するときは `value` か `equal` を使います。

## 型・計算量と注意点

- 法は $P=2^{61}-1$ です。各バイトを `unsigned char` として扱い、$F_{i+1}=B F_i+s_i$ と $G_{i+1}=G_i+s_i B^i$ を保持します。逆順は $(G_r-G_l)B^{-l}$ で得られ、追記で過去の値を更新する必要がありません。
- `MultiRollingHash<K>` の本数 $K$ はコンパイル時に決まります。`DoubleRollingHash` は 2 本、`TripleRollingHash` は 3 本です。`SequenceRollingHash<T,K>` は既定 1 本です。基数を揃えるには `RollingHashContext<K>` をコピーして渡します。`context()` と `base()` で取得できます。
- 以下は $K$ を固定した計算量です。構築・入力列のハッシュ化は $O(n+1)$、$m$ 要素の追記は償却 $O(m+1)$、末尾削除、区間取得、回文・一致判定は $O(1)$ です。`reserve` は確保する長さに対して線形です。
- LCP・LCS と辞書順比較は短い方の長さを $d$ として $O(\log(d+2))$ です。先頭または末尾を比較し、全長の一致を調べた後、短い一致を指数探索して二分探索します。検索はパターンのハッシュがあれば $O(n+1)$、入力列ならさらに $O(m+1)$ です。
- 合成は必要な累乗があれば $O(1)$、反復は $O(\log(k+2))$ です。表にない指数 $e$ は $O(\log(e+2))$ で計算します。反復長に比例した配列は作りません。
- 文字列のハッシュ表は 1 本あたり $16(n+1)$ バイト、`ForwardRollingHash` は $8(n+1)$ バイトです。半分になるのはこのハッシュ表だけで、共有の累乗表や整数列が保持する元の要素などは含みません。容量の余りも除きます。前方専用では `get_rev`、`get_reversed`、`is_palindrome` を使用できません。整数列は比較用に元の要素も保持します。
- 既定の基数は実行ごとに乱数で選ばれるため、入力を固定した衝突攻撃は成立しにくくなっています。基数を許容集合 $[256,P-2]$ から一様に選ぶと仮定すると、基数を知らずに固定した長さ $L$ 以下の異なるバイト列が一回の比較で偶然一致する確率は、高々 $L/P$ 程度です。これはその仮定下で入力があらかじめ固定されている場合の上界です。実装は乱数から基数を作りますが、その分布が一様であることや、実行結果を見て入力を変える適応的な攻撃への耐性は保証しません。比較回数が多いときや $L$ が大きいときは `DoubleRollingHash` を使います。
- ハッシュの一致には衝突の可能性があります。厳密に確かめるには、パターン照合なら `String/MP.hpp` の失敗関数を使う KMP 法、固定した列の多数の区間を比べるなら次の `SuffixArray` が使えます。
- [SuffixArray](https://mkr33m.github.io/mkreem_library/String/SuffixArray.hpp.html)（`String/SuffixArray.hpp`）は、文字列と整数列の区間を衝突なしで比べます。`SuffixArray sa(s)` を作れば `sa.equal(l,r,x,y)`、`sa.lcp(l,r,x,y)`、`sa.compare(l,r,x,y)`、`sa.less(l,r,x,y)` を使え、引数と戻り値は `RollingHash` の比較関数から `b` を省いた形と同じです。構築後の列は変更できず、追記、`lcs`、回文判定、ハッシュの合成は使えません。LCP 配列の RMQ は最初に必要になった問い合わせで一度だけ構築され、以後の比較は 1 回 $O(1)$ です。複数の文字列どうしの比較には [GeneralizedSuffixArray](https://mkr33m.github.io/mkreem_library/String/GeneralizedSuffixArray.hpp.html) を使います。
