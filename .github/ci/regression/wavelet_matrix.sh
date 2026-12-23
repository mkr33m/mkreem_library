# Compare against independent brute-force models in diagnostic and optimized builds.
for name in wavelet_matrix wavelet_matrix_sum dynamic_wavelet_matrix; do
    exe="$RUNNER_TEMP/$name"
    g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
        -fno-sanitize-recover=all "tests/$name.cpp" -o "$exe"
    "$exe"
    clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror "tests/$name.cpp" -o "$exe-release"
    "$exe-release"
done

# 通常のビルドに加え、対応 CPU では 8 要素の安定分割も検査する。
if grep -qw avx2 /proc/cpuinfo; then
    g++ -std=c++17 -O2 -mavx2 -Wall -Wextra -Werror tests/wavelet_matrix.cpp -o "$RUNNER_TEMP/wavelet-avx2"
    "$RUNNER_TEMP/wavelet-avx2"
fi
