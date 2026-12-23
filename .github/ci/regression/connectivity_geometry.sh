set -euo pipefail
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie \
  tests/connectivity_geometry.cpp -o "$RUNNER_TEMP/connectivity-geometry"
"$RUNNER_TEMP/connectivity-geometry"
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/input_standalone.cpp -o "$RUNNER_TEMP/input-standalone"
input="ok -1234567890123456789012345"
test "$(echo "$input" | "$RUNNER_TEMP/input-standalone")" = "$input"
