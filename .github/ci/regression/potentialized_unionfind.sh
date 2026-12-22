# Check ordinary, rollback, historical, bipartite and aggregate queries
for part in unionfind history components; do
  test="potentialized_$part"
  g++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    "tests/$test.cpp" -o "$RUNNER_TEMP/$test"
  "$RUNNER_TEMP/$test"
done
clang++ -std=c++20 -DNDEBUG -O2 -Wall -Wextra -Werror \
  tests/potentialized_unionfind.cpp -o "$RUNNER_TEMP/potentialized-release"
"$RUNNER_TEMP/potentialized-release"

# Compile and run the self-contained examples on each reference page.
python - "$RUNNER_TEMP" <<'PY'
from pathlib import Path
import re
import subprocess
import sys

exe = Path(sys.argv[1]) / 'potentialized-example'
for name in (
    'Potentialized_UnionFind',
    'RollbackPotentializedUnionFind',
    'PartiallyPersistentPotentializedUnionFind',
    'BipartiteUnionFind',
    'PotentializedUnionFindWithData',
):
    page = Path('docs') / (name + '.md')
    blocks = re.findall(r'^```cpp\n(.*?)^```$', page.read_text(encoding='utf-8'), re.S | re.M)
    examples = [s for s in blocks if re.search(r'\bmain\s*\(', s)]
    if not examples:
        raise ValueError(f'Missing usage example in {page}')
    for source in examples:
        subprocess.run(['g++', '-std=c++17', '-I.', '-Iac-library', '-x', 'c++', '-', '-o', exe],
                       input=source, text=True, check=True)
        subprocess.run([exe], stdin=subprocess.DEVNULL, timeout=10, check=True)
    print(f'Checked {page} ({len(examples)} examples)', flush=True)
PY
