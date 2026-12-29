set -euo pipefail
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie \
    tests/input_vector.cpp -o "$RUNNER_TEMP/input-vector"
"$RUNNER_TEMP/input-vector"

{
    cat <<'INPUT'
2 -5000000000 #
1 7
2 1
.#
#.
1 2 3 4
1 2 3 4 5 6
1 2 3 4 5 6 7 8
1 2 3 4 5 6 7 8 9 10
1 2 3 4 5 6
1 2 3 4 5 6 7 8
3 x ab 6000000000
-7 ? cd -9
42 abc 1.25 -5e-1 1267650600228229401496703205376
1 2 3 4
INPUT
    seq -10000 9999
    printf 91
} > "$RUNNER_TEMP/input-data"

for mode in cin fast; do
    flags=()
    if [[ $mode == fast ]]; then
        flags+=(-include Others/FastIO.hpp -DINPUT_FASTIO)
    fi
    g++ -std=c++17 -O2 -Wall -Wextra -Werror "${flags[@]}" tests/input_modes.cpp -o "$RUNNER_TEMP/input-$mode"
    "$RUNNER_TEMP/input-$mode" < "$RUNNER_TEMP/input-data"
done

python3 tools/submission.py tests/verify/input/unionfind.test.cpp > "$RUNNER_TEMP/input-bundle.cpp"
env -u CPLUS_INCLUDE_PATH g++ -std=c++17 -O2 "$RUNNER_TEMP/input-bundle.cpp" -o "$RUNNER_TEMP/input-bundle"
test "$(printf '3 3\n0 0 1\n1 0 1\n1 0 2\n' | "$RUNNER_TEMP/input-bundle")" = $'1\n0'
