acl=$(bash tools/fetch_acl.sh "$RUNNER_TEMP")
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -I. -isystem "$acl" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/modint.cpp -o "$RUNNER_TEMP/modint"
"$RUNNER_TEMP/modint"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I. -isystem "$acl" -DMODINT_PORTABLE \
    tests/modint.cpp -o "$RUNNER_TEMP/modint-clang"
"$RUNNER_TEMP/modint-clang"

g++ -std=c++17 -O2 -Wall -Wextra -Werror -I. \
    tests/modint_integration.cpp -o "$RUNNER_TEMP/modint-integration"
"$RUNNER_TEMP/modint-integration"
g++ -std=c++17 -O2 -I. -DMKREEM_RECURRENCE_PORTABLE -DMODINT_PORTABLE -DCONVOLUTION_PORTABLE \
    tests/modint_integration.cpp -o "$RUNNER_TEMP/modint-portable"
"$RUNNER_TEMP/modint-portable"

g++ -std=c++17 -O2 -I. -isystem "$acl" -Wall -Wextra -Werror \
    tests/modint_series.cpp -o "$RUNNER_TEMP/modint-series"
"$RUNNER_TEMP/modint-series"
clang++ -std=c++20 -O1 -g -I. -isystem "$acl" -DMODINT_PORTABLE \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/modint_series.cpp -o "$RUNNER_TEMP/modint-series-portable"
"$RUNNER_TEMP/modint-series-portable"
