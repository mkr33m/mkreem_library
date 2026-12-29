g++ -std=c++17 -O2 -Wall -Wextra -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/fps"
"$RUNNER_TEMP/fps"
# One authorized run. Never retry a POST or expose submission IDs in the public log.
PYTHONPATH=tools python3 - <<'PY'
import collections, http.client, json, os, pathlib, random, re, subprocess, time
from submission import bundle, logical_lines

event = json.loads(pathlib.Path(os.environ["GITHUB_EVENT_PATH"]).read_text())
if (os.environ["GITHUB_EVENT_NAME"] != "pull_request" or event.get("number") != 169 or
    event.get("action") != "synchronize" or event.get("before") != "dc821062dc268b3b5326dad808d64203a7ce46af" or
    os.environ["GITHUB_RUN_ATTEMPT"] != "1" or os.environ["GITHUB_HEAD_REF"] != "feature/formal-power-series"):
    print("Not the selected PR update, online verification skipped")
    raise SystemExit

samples = {
    "inv_of_formal_power_series": ("4\n1 998244352 0 0\n", [1, 1, 1, 1]),
    "exp_of_formal_power_series": ("3\n0 2 0\n", [1, 2, 2]),
    "log_of_formal_power_series": ("3\n1 2 0\n", [0, 2, 998244351]),
    "pow_of_formal_power_series": ("4 3\n1 2 0 0\n", [1, 6, 12, 8]),
    "sqrt_of_formal_power_series": ("4\n4 4 1 0\n", [2, 1, 0, 0]),
    "polynomial_taylor_shift": ("3 2\n1 2 3\n", [17, 14, 3]),
    "division_of_polynomials": ("3 2\n2 2 1\n1 1\n", [2, 1, 1, 1, 1]),
    "product_of_polynomial_sequence": ("3\n1 1 1\n1 2 1\n0 3\n", [6, 9, 3]),
}
srcs = {}
tmp = pathlib.Path(os.environ["RUNNER_TEMP"])
for name, (data, expected) in samples.items():
    raw = bundle(f"tests/verify/fps/{name}.test.cpp")
    assert not re.search(r"copyright|spdx|license|著作権|©", raw, re.I)
    lines = ["".join(" " if k == "comment" else v for k, v in line).strip() for line in logical_lines(raw)]
    source = "\n".join(l for l in lines if l) + "\n"
    assert not re.search(r"mkreem|mkr33m|github|/home/|[a-z]:\\|#line\b|https?://", source, re.I)
    assert len(source.encode()) < 1024**2
    (tmp / "main.cpp").write_text(source)
    subprocess.run(["g++","-std=c++23","-O2","-march=native","-DEVAL","-DONLINE_JUDGE","main.cpp","-o","answer"], cwd=tmp, check=True)
    out = subprocess.check_output([tmp / "answer"], cwd=tmp, input=data.encode(), timeout=10)
    assert list(map(int, out.split())) == expected, name
    srcs[name] = source
print("8 anonymous bundles compiled and passed smoke tests", flush=True)

def request(path, body=None):
    conn = http.client.HTTPSConnection("v3.api.judge.yosupo.jp", timeout=30)
    try:
        if body is None:
            conn.request("GET", path)
        else:
            conn.request("POST", path, json.dumps(body).encode(), {"Content-Type":"application/json"})
        r = conn.getresponse()
        if r.status != 200:
            raise ValueError("HTTP " + str(r.status))
        return json.loads(r.read())
    finally:
        conn.close()

names = list(srcs)
random.SystemRandom().shuffle(names)
verdicts = collections.Counter()
for name in names:
    try:
        res = request("/submit", dict(lang="cpp", problem=name, source=srcs[name]))
        sid = res["id"]
    except Exception as err:
        print("Submission not confirmed, not retrying:", name, type(err).__name__, flush=True)
        verdicts["unconfirmed"] += 1
        continue
    status = "pending"
    for _ in range(22):
        time.sleep(3)
        try:
            info = request("/submissions/" + str(sid))
        except Exception:
            continue
        v = info["overview"]
        assert not v.get("user_name") and v["problem_name"] == name and v["lang"] == "cpp"
        if v["status"] in {"AC","WA","TLE","RE","MLE","CE","IE","OLE","PE"}:
            status = v["status"]
            break
    verdicts[status] += 1
    if status != "AC":
        print(name, status, flush=True)
print("Library Checker, anonymous:", dict(verdicts), flush=True)
assert verdicts["AC"] == 8
PY
mkdir "$RUNNER_TEMP/headers"
git ls-files -z -- '*.hpp' gen.py default_libraries.txt | tar -cf - --null -T - | tar -xf - -C "$RUNNER_TEMP/headers"
(
    cd "$RUNNER_TEMP/headers"
    python3 gen.py
    python3 gen.py check
)
cmp "$RUNNER_TEMP/headers/all_includes.hpp" all_includes.hpp
g++ -std=c++17 -O3 -DNDEBUG -I. benchmarks/formal_power_series.cpp -o "$RUNNER_TEMP/timing"
echo 'Revised FPS timings'
"$RUNNER_TEMP/timing"
mkdir -p "$RUNNER_TEMP/first/Math"
old="$RUNNER_TEMP/first/Math/FormalPowerSeries.hpp"
if curl -fsSL --retry 2 --max-time 15 'https://raw.githubusercontent.com/mkr33m/mkreem_library/1e08975a317d3a000cd2844c0146a57231ddbc25/Math/FormalPowerSeries.hpp' >"$old" && [[ "$(git hash-object "$old")" == '720e9f73230acf56890b35d401455af3f7eccb71' ]]; then
    g++ -std=c++17 -O3 -DNDEBUG -I"$RUNNER_TEMP/first" -I. -IMath benchmarks/formal_power_series.cpp -o "$RUNNER_TEMP/baseline"
    echo 'Initial FPS timings'
    "$RUNNER_TEMP/baseline"
fi
clang++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -DCONVOLUTION_PORTABLE -DMODINT_PORTABLE -I. tests/formal_power_series.cpp -o "$RUNNER_TEMP/sanitized"
"$RUNNER_TEMP/sanitized"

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
    print(f"FPS reference examples checked: {examples}")
PY
