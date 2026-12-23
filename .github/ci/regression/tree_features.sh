# Heavy-light paths, binary lifting, virtual trees and centroid decomposition
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -Iac-library -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/tree_features.cpp -o "$RUNNER_TEMP/tree-features"
"$RUNNER_TEMP/tree-features"
