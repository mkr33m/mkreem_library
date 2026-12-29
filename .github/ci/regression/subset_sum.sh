work=$(mktemp -d "$RUNNER_TEMP/subset-includes.XXXXXX")
cp -r Algorithm DataStructure Geometry Graph Math Others String gen.py default_libraries.txt "$work/"
(cd "$work" && python3 gen.py && python3 gen.py check)
cmp "$work/all_includes.hpp" all_includes.hpp
cmp "$work/default_includes.hpp" default_includes.hpp

exe="$RUNNER_TEMP/subset_sum"
g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/subset_sum.cpp -o "$exe"
"$exe"
clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror tests/subset_sum.cpp -o "$exe-release"
"$exe-release"

if [[ -f docs/SubsetSum.md ]]; then
    awk '/^```cpp$/ {code=1; next} /^```$/ && code {exit} code' docs/SubsetSum.md > "$exe.cpp"
    g++ -std=c++17 -I. "$exe.cpp" -o "$exe-example"
    "$exe-example"
fi
