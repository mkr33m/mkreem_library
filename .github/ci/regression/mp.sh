for name in mp_core mp_online mp_tree; do
    exe="$RUNNER_TEMP/$name"
    g++ -std=c++17 -O1 -I. -Wall -Wextra -Werror -fsanitize=address,undefined \
        -fno-sanitize-recover=all "tests/$name.cpp" -o "$exe"
    "$exe"
    clang++ -std=c++20 -O3 -I. -Wall -Wextra -Werror -funsigned-char "tests/$name.cpp" -o "$exe-release"
    "$exe-release"
done
