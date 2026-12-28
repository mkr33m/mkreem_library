acl=$(bash tools/fetch_acl.sh "$RUNNER_TEMP")
# Min-cost flow against ACL, exhaustive primal optima and dual certificates.
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -I. -isystem "$acl" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/min_cost_flow_regression.cpp -o "$RUNNER_TEMP/min-cost-flow"
"$RUNNER_TEMP/min-cost-flow"
clang++ -std=c++20 -O2 -Wall -Wextra -Werror -I. -isystem "$acl" \
    tests/min_cost_flow_regression.cpp -o "$RUNNER_TEMP/min-cost-flow-clang"
"$RUNNER_TEMP/min-cost-flow-clang"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -I. \
    -fsanitize=undefined -fno-sanitize-recover=all \
    tests/assignment_regression.cpp -o "$RUNNER_TEMP/assignment"
"$RUNNER_TEMP/assignment"
