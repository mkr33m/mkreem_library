g++ -std=c++17 -O2 -Wall -Wextra -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/fps"
"$RUNNER_TEMP/fps"
clang++ -std=c++17 -O2 -DCONVOLUTION_PORTABLE -DMODINT_PORTABLE -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/portable"
"$RUNNER_TEMP/portable"

# AVX-512 を有効にしてビルドした場合の経路も対応ランナーで検査する。
if grep -qw avx512f /proc/cpuinfo; then
    g++ -std=c++17 -O2 -march=native -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/fps_native"
    "$RUNNER_TEMP/fps_native"
fi

# Check the complete examples and their expected output from the reference.
python3 - "$RUNNER_TEMP" <<'PY'
import pathlib, re, subprocess, sys

tmp = pathlib.Path(sys.argv[1])
page = pathlib.Path("docs/FormalPowerSeries.md")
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
assert examples > 0, "Missing FPS reference examples"
print(f"FPS reference examples checked: {examples}")
PY
