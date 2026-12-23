# Compare grid paths and component labels against all-pairs distances.
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  tests/grid_search.cpp -o "$RUNNER_TEMP/grid-search"
"$RUNNER_TEMP/grid-search"
