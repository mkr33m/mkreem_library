# メビウス変換と AND 畳み込みの比較

[実行コード](mobius.cpp.in) は変更前の [484c3d9](https://github.com/mkr33m/mkreem_library/tree/484c3d931dba41afd2834566afc104034a124b9a) と変更後のヘッダーを同じ実行ファイルに入れ、同じ配列で全出力を照合します。[従来の測定](zeta_mobius.md) の自動選択版が今回の変更前に相当します。従来の記録は部分集合ゼータ変換の値です。

## 測定方法

リポジトリのルートで以下を実行します。AVX2 対応の x86-64 を使用します。

```sh
tmp=$(mktemp -d)
ACL_INCLUDE_DIR=$(bash tools/fetch_acl.sh "$tmp")
rev=484c3d931dba41afd2834566afc104034a124b9a
{
    git show "$rev:Math/zeta_mobius.hpp"
    git show "$rev:Math/bitwise_convolution.hpp"
} | sed '/^#include/d; /^namespace atcoder {$/,/^}$/d' > "$tmp/before.inc"
g++ -std=c++17 -O3 -DNDEBUG -I. -I"$ACL_INCLUDE_DIR" -I"$tmp" -x c++ benchmarks/mobius.cpp.in -o "$tmp/bench"
"$tmp/bench"
```

- 長さは $2^n$。乱数は `std::mt19937(20261223)` を共有し、整数は $-50$ 以上 $50$ 以下、modint は乱数を法で割った余りとします。
- 各方式を 1 回ずつウォームアップし、実行順をずらしながら各 11 回の中央値をミリ秒で記録します。入力生成・復元・結果照合・入出力は時間に含めません。AND は 2 配列をムーブして渡し、順変換 2 回・積・逆変換まで含めます。
- AND で比較する再帰版は [adamant 氏の解説](https://codeforces.com/blog/entry/151162) を参考に、長さをテンプレート引数にして半分ずつ再帰し、ACL の同じ型を使って独立に実装したものです。ジャッジの提出そのものとは入出力・型やコンパイル条件が異なります。
- `before_ms` は変更前、`after_ms` は変更後、`speedup` は変更前の時間を変更後の時間で割った値、`recursive_ms` は AND の再帰版です。

## 測定結果

Windows、Core i7-1255U、MinGW-w64 GCC 12.2.0、論理 CPU 2 固定での[測定値](mobius.csv)です。OS の負荷や電力制限によって時間は変動します。別環境での所要時間やジャッジの順位を保証する値ではありません。

| $n=20$ の処理 | 変更前 (ms) | 変更後 (ms) | 倍率 |
| --- | ---: | ---: | ---: |
| int 部分集合メビウス | 2.305 | 1.289 | 1.79 |
| long long 部分集合メビウス | 14.273 | 9.509 | 1.50 |
| mod 998244353 部分集合メビウス | 4.088 | 2.203 | 1.86 |
| mod 998244353 上位集合メビウス | 4.223 | 2.119 | 1.99 |
| mod 998244353 AND 畳み込み | 20.029 | 11.789 | 1.70 |
