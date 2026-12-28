if grep -qw avx2 /proc/cpuinfo; then
    grep -m1 'model name' /proc/cpuinfo
    g++ --version
    g++ -std=c++20 -O3 -mavx2 -DNDEBUG -I. benchmarks/sparse_fps_exp.cpp -o "$RUNNER_TEMP/sparse-exp"
    "$RUNNER_TEMP/sparse-exp" >/dev/null
fi

g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -I. -Iac-library \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/modint.cpp -o "$RUNNER_TEMP/modint"
"$RUNNER_TEMP/modint"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I. -Iac-library -DMODINT_PORTABLE \
    tests/modint.cpp -o "$RUNNER_TEMP/modint-clang"
"$RUNNER_TEMP/modint-clang"

g++ -std=c++17 -O2 -Wall -Wextra -Werror -I. -Iac-library \
    tests/modint_integration.cpp -o "$RUNNER_TEMP/modint-integration"
"$RUNNER_TEMP/modint-integration"
g++ -std=c++17 -O2 -I. -Iac-library -DMKREEM_RECURRENCE_PORTABLE \
    tests/modint_integration.cpp -o "$RUNNER_TEMP/modint-portable"
"$RUNNER_TEMP/modint-portable"

g++ -std=c++17 -O2 -I. -Iac-library -Wall -Wextra -Werror \
    tests/modint_series.cpp -o "$RUNNER_TEMP/modint-series"
"$RUNNER_TEMP/modint-series"
clang++ -std=c++20 -O1 -g -I. -Iac-library -DMODINT_PORTABLE \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/modint_series.cpp -o "$RUNNER_TEMP/modint-series-portable"
"$RUNNER_TEMP/modint-series-portable"
