# Test the real generated documentation and highlighted C++ offline.
work=$(mktemp -d "$RUNNER_TEMP/page-search.XXXXXX")
{
    sed "/<head>/a <meta http-equiv=\"Content-Security-Policy\" content=\"default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'\">" "${1:-_site/Math/Binom.hpp.html}"
    cat <<'HTML'
<script>
const bar = document.getElementById("library-search");
const input = bar.querySelector("input");
const [previous, next] = bar.querySelectorAll("button");
const counter = bar.querySelector("[role=status]");
const active = () => CSS.highlights.get("page-current")?.values().next().value;
const source = document.getElementById("unbundled").parentElement.nextElementSibling;
const bundle = document.getElementById("bundled").parentElement.nextElementSibling;
bundle.style.display = "none";
const original = source.innerHTML;
function check(condition, message) {
    if (!condition) {
        document.body.textContent = message + " (" + counter.textContent + ")";
        throw new Error(message);
    }
}
function key(key, options = {}) {
    return document.activeElement.dispatchEvent(new KeyboardEvent("keydown",
        {key, bubbles: true, cancelable: true, ...options}));
}
function query(value) {
    input.value = value;
    input.dispatchEvent(new Event("input", {bubbles: true}));
}
check(input.offsetHeight && previous.disabled && next.disabled, "initial state");
check(bar.scrollWidth <= bar.clientWidth, "narrow layout");
check(key("f", {ctrlKey: true}) && key("/", {isComposing: true}), "native find and IME");
key("/");
check(document.activeElement === input && key("/"), "shortcut and typing");
query("重複組み合わせ");
check(active()?.toString() === "hom(n, k)" && active().startContainer.parentElement.closest("td"), "alias");
check(new URLSearchParams(bar.querySelector("a").hash.slice(1)).get("q") === input.value, "catalog link");
query("重複組合せ");
check(active()?.toString() === "hom(n, k)", "alternate spelling");
query("ＨＯＭ(n,k)");
check(active()?.toString() === "hom(n, k)", "full-width, case and comma spacing");
query("c.hom(3, 2)");
check(active()?.toString() === "c.hom(3, 2)" && active().startContainer !== active().endContainer, "syntax spans");
query("hom");
const hits = [...CSS.highlights.get("page-hit")];
check(hits.length > 2 && hits.some(range => source.contains(range.startContainer)), "source search");
check(hits.every(range => !bundle.contains(range.startContainer)), "hidden bundle");
check(counter.textContent === "1/" + hits.length && !next.disabled, "counter");
key("Enter", {isComposing: true});
check(active() === hits[0], "IME confirmation");
key("Enter");
check(active() === hits[1] && document.activeElement === input, "Enter");
key("Enter", {shiftKey: true});
check(active() === hits[0], "Shift+Enter");
previous.click();
check(active() === hits.at(-1), "wrap backwards");
const rect = active().getBoundingClientRect();
check(rect.top >= bar.getBoundingClientRect().bottom && rect.bottom <= innerHeight, "scroll to code");
next.click();
check(active() === hits[0], "wrap forwards");
query(".*[");
check(!active() && !CSS.highlights.has("page-hit") && next.disabled && counter.textContent === "0件", "literal punctuation");
const wide = document.createElement("table");
wide.style.width = "260px";
wide.style.whiteSpace = "nowrap";
const row = wide.insertRow();
row.insertCell().textContent = "W".repeat(120);
row.insertCell().textContent = "wide_column";
bar.parentElement.append(wide);
query("wide_column");
const cell = active().getBoundingClientRect();
check(wide.scrollLeft > 0 && cell.left >= wide.getBoundingClientRect().left &&
    cell.right <= wide.getBoundingClientRect().right, "reveal a wide table cell");
query("ページ内を検索");
check(!active(), "ignore controls and scripts");
query("hom");
key("Escape");
check(!input.value && !counter.textContent && !active() && !CSS.highlights.has("page-hit"), "escape");
check(source.innerHTML === original, "source preserved");
document.body.textContent = "Page search passed";
</script>
HTML
} > "$work/page.html"
timeout 30s google-chrome --headless --window-size=390,780 --user-data-dir="$work/profile" \
    --dump-dom "file://$work/page.html" > "$work/result.html" 2>"$work/chrome.log" || {
    tail "$work/chrome.log"
    exit 1
}
grep -Eo '<body[^>]*>Page search passed' "$work/result.html" || {
    tail -c 500 "$work/result.html"
    exit 1
}
