# Regenerate in isolation so concurrent suites can read the checkout unchanged.
dir="$RUNNER_TEMP/link-cut-tree"
mkdir -p "$dir"
cp gen.py default_libraries.txt "$dir/"
find Algorithm DataStructure Geometry Graph Math Others String -name '*.hpp' -exec cp --parents {} "$dir/" \;
(cd "$dir" && python3 gen.py && python3 gen.py check)
cmp "$dir/all_includes.hpp" all_includes.hpp
cmp "$dir/default_includes.hpp" default_includes.hpp

for test in link_cut_tree offline_dynamic_tree; do
    g++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
        -fno-sanitize-recover=all "tests/$test.cpp" -o "$dir/test"
    "$dir/test"
    clang++ -std=c++20 -O3 -DNDEBUG -Wall -Wextra -Werror "tests/$test.cpp" -o "$dir/release"
    "$dir/release"
done
g++ -std=c++17 -O3 -DNDEBUG benchmarks/link_cut_tree.cpp -o "$dir/bench"
"$dir/bench"

# Compile each self-contained example in isolation.
python3 - "$dir" <<'PY'
import pathlib, re, sys
for name in ["LinkCutTree", "OfflineDynamicTreePath", "OfflineDynamicForestSum"]:
    doc = pathlib.Path(f"docs/{name}.md").read_text()
    examples = [s for s in re.findall(r"^```cpp\n(.*?)^```", doc, re.M | re.S) if "int main(" in s]
    if not examples:
        raise SystemExit(f"Missing {name} examples")
    for i, code in enumerate(examples):
        pathlib.Path(sys.argv[1], f"example-{name}-{i}.cpp").write_text(code)
PY
for example in "$dir"/example-*.cpp; do
    g++ -std=c++17 -Wall -Wextra -Werror -I. "$example" -o "$dir/example"
    "$dir/example"
    echo "Passed ${example##*/}"
done
