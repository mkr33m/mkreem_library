# Exercise the generated page offline, without altering the Pages artifact.
work=$(mktemp -d "$RUNNER_TEMP/library-search.XXXXXX")
{
    sed "/<head>/a <meta http-equiv=\"Content-Security-Policy\" content=\"default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'\">" _site/index.html
    cat <<'HTML'
<script>
const input = document.getElementById("library-query");
const list = document.getElementById("reference-list");
const results = document.getElementById("library-results");
function check(condition, message) {
    if (!condition) {
        document.body.textContent = message;
        throw new Error(message);
    }
}
function key(key, isComposing = false) {
    document.activeElement.dispatchEvent(new KeyboardEvent("keydown", {key, isComposing, bubbles: true, cancelable: true}));
}
function query(value, file) {
    input.value = value;
    input.dispatchEvent(new Event("input", {bubbles: true}));
    check(list.hidden && !results.hidden, "results hidden");
    const link = results.querySelector("a");
    if (file) check(link?.href.endsWith("/" + file), value + " → " + link?.href);
    else check(!link && document.querySelector("#library-search [role=status]").textContent.includes("見つかりません"), "no matches");
}
check(input.value === "hom" && results.querySelector("a")?.href.endsWith("/Math/Binom.hpp"), "query from library page");
key("/");
key("Escape");
check(input.offsetHeight && !list.hidden && list.textContent.includes("Verification Files"), "initial list");
input.blur();
key("/");
check(document.activeElement === input, "shortcut");
query("重複組み合わせ", "Math/Binom.hpp");
check(results.children[1]?.querySelector("a").href.endsWith("/Algorithm/combinatorial_enumeration.hpp"), "enumeration");
query("重複組合せ", "Math/Binom.hpp");
query("セグ", "DataStructure/Segtree.hpp");
query("セグ木", "DataStructure/Segtree.hpp");
query("遅延セグ木", "DataStructure/LazySegtree.hpp");
query("セグ木　遅延", "DataStructure/LazySegtree.hpp");
query("Lazy Segment Tree", "DataStructure/LazySegtree.hpp");
query("２次元セグ木", "DataStructure/Segtree2D.hpp");
query("区間和", "DataStructure/PrefixSum.hpp");
query("ＢＩＴ", "DataStructure/FenwickTree.hpp");
query("Z_algorithm", "String/ZAlgorithm.hpp");
query("並列二分探索", "Algorithm/parallel_binary_search.hpp");
query("最小費用流", "Graph/MinCostFlow.hpp");
let opened;
results.addEventListener("click", event => { event.preventDefault(); opened = event.target; });
key("Enter", true);
check(!opened, "IME confirmation navigated");
key("Enter");
check(opened === results.querySelector("a"), "open top match");
key("ArrowDown");
check(document.activeElement === opened, "focus top match");
key("ArrowUp");
check(document.activeElement === input, "focus query");
query("segtree", "DataStructure/Segtree.hpp");
key("ArrowDown");
key("ArrowDown");
check(document.activeElement === results.children[1].querySelector("a"), "next match");
key("ArrowUp");
check(document.activeElement === results.querySelector("a"), "previous match");
key("Escape");
check(document.activeElement === input && !list.hidden, "escape from match");
query("<missing-library>");
key("Escape");
check(input.value === "" && !list.hidden && results.hidden, "restore list");
document.body.textContent = "Library search passed for " + list.querySelectorAll("[data-path]").length + " entries";
</script>
HTML
} > "$work/index.html"
timeout 30s google-chrome --headless --user-data-dir="$work/profile" --dump-dom \
    "file://$work/index.html#q=hom" > "$work/result.html" 2>"$work/chrome.log" || {
    tail "$work/chrome.log"
    exit 1
}
grep -Eo '<body[^>]*>Library search passed for [0-9]+ entries' "$work/result.html" || {
    tail -c 500 "$work/result.html"
    exit 1
}
