# Compare sliding extrema indices with a direct scan, including ties and proxies.
g++ -std=c++17 -O2 -I. -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    tests/perf_SlidingWindow.cpp -o "$RUNNER_TEMP/sliding_window"
"$RUNNER_TEMP/sliding_window"
