# FastIO のバッファ境界、一括読みとスカラ読みを比較する。
for mode in native scalar; do
    flags=()
    if [[ $mode == scalar ]]; then flags+=(-U__BYTE_ORDER__); fi
    g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
        "${flags[@]}" tests/fast_io.cpp -o "$RUNNER_TEMP/fast-io-$mode"
    "$RUNNER_TEMP/fast-io-$mode"
done
