g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    tests/contest_graph_io.cpp -o "$RUNNER_TEMP/contest-graph-io"
"$RUNNER_TEMP/contest-graph-io"
