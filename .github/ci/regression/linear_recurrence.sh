g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/regression/linear_recurrence.cpp -o "$RUNNER_TEMP/linear-recurrence"
"$RUNNER_TEMP/linear-recurrence"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -DMKREEM_RECURRENCE_PORTABLE \
    tests/regression/linear_recurrence.cpp -o "$RUNNER_TEMP/linear-recurrence-clang"
"$RUNNER_TEMP/linear-recurrence-clang"
