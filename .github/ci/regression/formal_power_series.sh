g++ -std=c++17 -O2 -Wall -Wextra -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/fps"
"$RUNNER_TEMP/fps"
clang++ -std=c++17 -O2 -DCONVOLUTION_PORTABLE -DMODINT_PORTABLE -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/portable"
"$RUNNER_TEMP/portable"

# Check the complete examples and their expected output from the reference.
python3 - "$RUNNER_TEMP" <<'PY'
import pathlib, re, subprocess, sys

tmp = pathlib.Path(sys.argv[1])
page = pathlib.Path("docs/FormalPowerSeries.md")
if page.exists():
    blocks = re.findall(r"^```(cpp)?\n(.*?)^```", page.read_text(), re.M | re.S)
    examples = 0
    for (lang, code), (out_lang, out) in zip(blocks, blocks[1:]):
        if not lang or out_lang or "int main(" not in code:
            continue
        (tmp / "example.cpp").write_text(code)
        subprocess.run(["g++", "-std=c++17", "-I.", tmp / "example.cpp", "-o", tmp / "example"], check=True)
        actual = subprocess.check_output([tmp / "example"], input="", text=True, timeout=5)
        assert actual.strip() == out.strip(), (actual, out)
        examples += 1
    assert examples == 3, "Expected three runnable FPS reference examples"
    print(f"FPS reference examples checked: {examples}")
PY
mkdir "$RUNNER_TEMP/headers"
git ls-files -z -- '*.hpp' gen.py default_libraries.txt | tar -cf - --null -T - | tar -xf - -C "$RUNNER_TEMP/headers"
(
    cd "$RUNNER_TEMP/headers"
    python3 gen.py
    python3 gen.py check
)
cmp "$RUNNER_TEMP/headers/all_includes.hpp" all_includes.hpp
