# Test library include generation
python tests/test_gen.py
python3 gen.py check
# 他のテストが読むヘッダーを上書きせず、実際の構成で再生成する。
mkdir "$RUNNER_TEMP/generated"
git archive HEAD -- gen.py default_libraries.txt '*.hpp' | tar -x -C "$RUNNER_TEMP/generated"
(
  cd "$RUNNER_TEMP/generated"
  python3 gen.py
  python3 gen.py check
)
for file in all_includes.hpp default_includes.hpp; do
  cmp "$file" "$RUNNER_TEMP/generated/$file"
done
python tests/check_standalone.py
g++ -std=c++20 tests/default_includes.cpp -o "$RUNNER_TEMP/default-includes"
"$RUNNER_TEMP/default-includes"
g++ -std=c++20 tests/default_includes_optional.cpp -o "$RUNNER_TEMP/default-includes-optional"
"$RUNNER_TEMP/default-includes-optional"

# Check bundled contest sources
for source in default_includes default_includes_optional; do
  oj-bundle -I . "tests/$source.cpp" > "$RUNNER_TEMP/$source-bundled.cpp"
  env -u CPLUS_INCLUDE_PATH g++ -std=c++20 "$RUNNER_TEMP/$source-bundled.cpp" -o "$RUNNER_TEMP/$source-bundled"
  "$RUNNER_TEMP/$source-bundled"
done

g++ -std=c++20 -x c++ -fsyntax-only all_includes.hpp
