(() => {
    const search = document.getElementById("library-search");
    const input = document.getElementById("library-query");
    const status = search.querySelector("[role=status]");
    const list = document.getElementById("reference-list");
    const results = document.getElementById("library-results");

    // Common names that are missing from the title or also match unrelated names.
    const aliases = {
        binom: ["重複組合せ", "nHr", "hom"],
        combinatorialenumeration: ["重複組合せ"],
        fenwicktree: ["BIT", "フェンウィック木", "フェニック木"],
        unionfind: ["DSU", "素集合", "ユニオンファインド"],
        linkcuttree: ["LCT", "動的木"],
        formalpowerseries: ["FPS", "形式的冪級数"],
        graph: ["ダイクストラ", "Dijkstra", "SCC", "強連結成分分解", "最短路", "最短経路"],
        heavylightlazy: ["HLD", "HL分解"],
        convexhulltrick: ["CHT"],
        prefixsum: ["累積和", "区間和"],
        prefixsum2d: ["二次元累積和"],
        mincostflow: ["最小費用流", "MCF"],
        maxflow: ["最大流", "最小カット"],
        staticrmq: ["RMQ", "区間最小値"],
        twosat: ["2-SAT"],
        bisect: ["二分探索"],
        rerootingdp: ["全方位木DP"],
    };

    function normalize(text) {
        return text.normalize("NFKC").toLowerCase().replace(/[\s_-]+/g, "")
            .replace(/組み?合わ?せ/g, "組合せ")
            .replace(/セグ(?:メント)?木?|segmenttree/g, "segtree")
            .replace(/遅延/g, "lazy").replace(/永続/g, "persistent")
            .replace(/双対/g, "dual").replace(/動的/g, "dynamic").replace(/圧縮/g, "compressed")
            .replace(/[二2]次元/g, "2d").replace(/2dsegtree/g, "segtree2d");
    }

    const entries = Array.from(list.querySelectorAll("li[data-path]"), row => {
        const name = normalize(row.dataset.path.split("/").pop().replace(/\.[^.]+$/, ""));
        const names = [name, ...(Object.hasOwn(aliases, name) ? aliases[name].map(normalize) : [])];
        const link = row.querySelector("a");
        const title = normalize(link.textContent + " " + row.dataset.path);
        const description = normalize(row.dataset.description);
        return {names, link, title, description};
    });

    function update() {
        const query = input.value.normalize("NFKC").replace(/segment\s+tree/gi, "segtree");
        const terms = query.split(/\s+/).map(normalize).filter(Boolean);
        const empty = terms.length === 0;
        list.hidden = !empty;
        results.hidden = empty;
        results.replaceChildren();
        status.textContent = "";
        if (empty) return;

        // Prefer exact names and aliases, then names containing all terms, then prose.
        const matches = [];
        const joined = terms.join("");
        for (const entry of entries) {
            const {names, title, description} = entry;
            if (!terms.every(term => names.some(name => name.includes(term)) ||
                title.includes(term) || description.includes(term))) continue;
            let rank = 4;
            if (names.includes(joined)) rank = 0;
            else if (terms.every(term => names.some(name => name.includes(term)))) {
                rank = names.some(name => name.startsWith(terms[0])) ? 1 : 2;
            } else if (terms.every(term => title.includes(term))) rank = 3;
            matches.push({rank, entry});
        }
        matches.sort((a, b) => a.rank - b.rank || a.entry.names[0].length - b.entry.names[0].length);
        for (const {entry} of matches) {
            const item = document.createElement("li");
            item.append(entry.link.cloneNode(true));
            results.append(item);
        }
        status.textContent = matches.length ? matches.length + " 件" : "見つかりません。別のキーワードを試してください。";
    }

    input.addEventListener("input", () => {
        update();
        // A sticky field can be used while scrolled deep into the original list.
        const heading = document.getElementById("library-heading");
        if (heading.getBoundingClientRect().bottom < 0) heading.scrollIntoView();
    });
    window.addEventListener("pageshow", update);
    document.addEventListener("keydown", event => {
        if (event.defaultPrevented || event.isComposing || event.keyCode === 229 ||
            event.ctrlKey || event.metaKey || event.altKey) return;

        const target = event.target;
        if (event.key === "/" && !target.isContentEditable && !target.closest("input, textarea, select")) {
            event.preventDefault();
            input.focus();
            input.select();
            return;
        }
        if (target !== input && !results.contains(target)) return;
        const first = results.querySelector("a");
        if (event.key === "Escape") {
            event.preventDefault();
            input.value = "";
            update();
            input.focus();
        } else if (event.key === "Enter" && target === input && first) {
            event.preventDefault();
            first.click();
        } else if (event.key === "ArrowDown" && first) {
            event.preventDefault();
            const next = target === input ? first : target.parentElement.nextElementSibling?.querySelector("a");
            next?.focus();
        } else if (event.key === "ArrowUp" && target !== input) {
            event.preventDefault();
            (target.parentElement.previousElementSibling?.querySelector("a") || input).focus();
        }
    });
    search.hidden = false;
    const query = new URLSearchParams(location.hash.slice(1)).get("q");
    if (query) {
        input.value = query;
        document.getElementById("library-heading").scrollIntoView();
    }
    update();
})();
