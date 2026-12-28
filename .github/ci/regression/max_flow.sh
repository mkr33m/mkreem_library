g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/regression/max_flow.cpp -o "$RUNNER_TEMP/max-flow"
"$RUNNER_TEMP/max-flow"
