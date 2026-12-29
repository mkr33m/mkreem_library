# Regenerate in isolation so concurrent suites can read the checkout unchanged.
dir="$RUNNER_TEMP/link-cut-tree"
mkdir -p "$dir"
cp gen.py default_libraries.txt "$dir/"
find Algorithm DataStructure Geometry Graph Math Others String -name '*.hpp' -exec cp --parents {} "$dir/" \;
(cd "$dir" && python3 gen.py && python3 gen.py check)
cmp "$dir/all_includes.hpp" all_includes.hpp
cmp "$dir/default_includes.hpp" default_includes.hpp

g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/link_cut_tree.cpp -o "$dir/test"
"$dir/test"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror tests/link_cut_tree.cpp -o "$dir/release"
"$dir/release"
g++ -std=c++17 -O3 -DNDEBUG benchmarks/link_cut_tree.cpp -o "$dir/bench"
"$dir/bench"

if [[ -f docs/LinkCutTree.md ]]; then
    awk '/^```cpp$/ { code=1; next } /^```$/ { if (code) exit } code' docs/LinkCutTree.md > "$dir/example.cpp"
    g++ -std=c++17 -Wall -Wextra -Werror -I. "$dir/example.cpp" -o "$dir/example"
    "$dir/example"
fi
