(() => {
    const bar = document.getElementById("library-search");
    const input = bar.querySelector("input");
    const status = bar.querySelector("[role=status]");
    const [previous, next] = bar.querySelectorAll("button");
    const catalog = bar.querySelector("a");
    const root = bar.parentElement;
    let matches = [];
    let current = 0;
    let fallback;

    // Full-width ASCII folds one-to-one, preserving the DOM's UTF-16 offsets.
    function fold(text) {
        return text.replace(/[！-～　]/g, c => c.normalize("NFKC"));
    }

    function pattern(query) {
        if (/^重複組み?合わ?せ$/.test(query)) {
            return /重複組み?合わ?せ|\bhom(?:_large)?\(n, k\)|\bfor_each_combination_with_repetition\b/g;
        }
        const escaped = fold(query).replace(/[.*+?^$()|[\]\\{}]/g, "\\$&");
        return new RegExp(escaped.replace(/,\s*/g, ",\\s*"), "gi");
    }

    // Search across inline tags (including syntax highlighting), never across
    // separate cells or paragraphs. Keep the original text and copy buttons intact.
    function find(expression) {
        const walker = document.createTreeWalker(root, NodeFilter.SHOW_ELEMENT | NodeFilter.SHOW_TEXT, {
            acceptNode(node) {
                if (node.nodeType === Node.TEXT_NODE) return NodeFilter.FILTER_ACCEPT;
                if (node === bar || node.matches("script, style, button, [hidden], [aria-hidden=true], .MathJax_Preview, .MathJax, .mjx-chtml") ||
                    node.style?.display === "none") return NodeFilter.FILTER_REJECT;
                return NodeFilter.FILTER_SKIP;
            },
        });
        let block, text = "", nodes = [];
        function collect() {
            let first = 0;
            for (const match of fold(text).matchAll(expression)) {
                const end = match.index + match[0].length;
                while (nodes[first].end <= match.index) ++first;
                let last = first;
                while (nodes[last].end < end) ++last;
                const range = document.createRange();
                range.setStart(nodes[first].node, match.index - nodes[first].start);
                range.setEnd(nodes[last].node, end - nodes[last].start);
                matches.push(range);
            }
        }
        for (let node; (node = walker.nextNode());) {
            const parent = node.parentElement.closest("p, li, th, td, pre, h1, h2, h3, h4, h5, h6, dt, dd, blockquote");
            if (!parent) continue;
            if (block !== parent) {
                collect();
                block = parent;
                nodes = [];
                text = "";
            }
            nodes.push({node, start: text.length, end: text.length + node.length});
            text += node.data;
        }
        collect();
    }

    function move(step) {
        if (!matches.length) return;
        current = (current + step + matches.length) % matches.length;
        status.textContent = (current + 1) + "/" + matches.length;
        const range = matches[current];
        const element = range.startContainer.parentElement;
        if (CSS.highlights) {
            CSS.highlights.set("page-current", new Highlight(range));
        } else {
            fallback?.classList.remove("page-current");
            fallback = element;
            fallback.classList.add("page-current");
        }
        // A single pre can be many screens tall. Scroll to the match itself.
        const box = range.getBoundingClientRect();
        const scroller = element.closest("pre, table");
        if (scroller && scroller.scrollWidth > scroller.clientWidth) {
            const bounds = scroller.getBoundingClientRect();
            if (box.left < bounds.left || box.right > bounds.right) {
                scroller.scrollLeft += box.left - bounds.left - 24;
            }
        }
        const height = window.visualViewport?.height || window.innerHeight;
        window.scrollBy(0, box.top - (height + bar.offsetHeight) / 2);
    }

    function search() {
        const query = input.value.trim();
        catalog.hash = query ? new URLSearchParams({q: query}).toString() : "";
        CSS.highlights?.delete("page-current");
        CSS.highlights?.delete("page-hit");
        fallback?.classList.remove("page-current");
        matches = [];
        current = 0;
        if (query) find(pattern(query));
        previous.disabled = next.disabled = matches.length < 2;
        status.textContent = query ? "0件" : "";
        if (CSS.highlights && matches.length) {
            const hits = new Highlight();
            for (const match of matches) hits.add(match);
            CSS.highlights.set("page-hit", hits);
        }
        move(0);
    }

    input.addEventListener("input", event => {
        if (!event.isComposing) search();
    });
    input.addEventListener("compositionend", search);
    previous.addEventListener("click", () => move(-1));
    next.addEventListener("click", () => move(1));
    document.addEventListener("keydown", event => {
        if (event.defaultPrevented || event.isComposing || event.keyCode === 229 ||
            event.ctrlKey || event.metaKey || event.altKey) return;
        const target = event.target;
        if (event.key === "/" && !target.isContentEditable && !target.closest("input, textarea, select")) {
            event.preventDefault();
            input.focus();
            input.select();
        } else if (event.key === "Enter" && target === input) {
            event.preventDefault();
            move(event.shiftKey ? -1 : 1);
        } else if (event.key === "Escape" && bar.contains(target)) {
            event.preventDefault();
            input.value = "";
            search();
            input.focus();
        }
    });
    // The verification-helper switches the visible source on a Bundle click.
    root.addEventListener("click", event => {
        if (event.target.closest(".code-bundle-btn") && input.value) search();
    });
    window.addEventListener("pageshow", () => {
        if (input.value) search();
    });
    bar.hidden = false;
})();
