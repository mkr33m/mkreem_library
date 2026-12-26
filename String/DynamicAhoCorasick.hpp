#ifndef DynamicAhoCorasick_HPP
#define DynamicAhoCorasick_HPP

#include "AhoCorasick.hpp"

// 追加辞書と削除辞書の差で重複を含めて数える。ID は削除後も再利用しない。
template<int siz, int base>
class DynamicAhoCorasick {
    using AC = AhoCorasick<siz, base>;
    struct Block {
        std::vector<int> ids;
        std::size_t mass = 0;
        AC ac;

        explicit Block(int count) : ac(count) {}
    };
    using Forest = std::vector<std::optional<Block>>;
    Forest added, removed;
    std::vector<std::string> patterns;
    std::vector<bool> live;
    int active = 0;

    // 文字列数ではなく Σ(|s|+1) で階層を決め、長い文字列の再構築回数も抑える。
    void push(Forest& forest, int id) {
        std::size_t mass = patterns[id].size() + 1;
        std::size_t nodes = mass;
        int count = 1;
        int k = 0;
        for (auto n = mass; n > 1; n >>= 1) ++k;
        const int first = k;
        while (k < int(forest.size()) && forest[k]) {
            const auto& b = *forest[k];
            mass += b.mass;
            count += int(b.ids.size());
            // 統合後も各 Trie の接頭辞はすべて残るので、最大頂点数が下界になる。
            nodes = std::max(nodes, std::size_t(b.ac.size()));
            ++k;
        }
        std::vector<int> ids;
        ids.reserve(count);
        ids.push_back(id);
        for (int i = first; i < k; ++i) {
            const auto& src = forest[i]->ids;
            ids.insert(ids.end(), src.begin(), src.end());
            forest[i].reset();
        }
        if (k >= int(forest.size())) forest.resize(k + 1);
        auto& b = forest[k].emplace(count);
        b.mass = mass;
        b.ids = std::move(ids);
        // 単独なら頂点数は確定。統合時は下界を 2 冪に切り上げて再確保を減らす。
        if (count > 1) {
            std::size_t capacity = 1;
            while (capacity < nodes) capacity *= 2;
            if (capacity <= INT_MAX) nodes = capacity;
        }
        if (nodes > 1) b.ac.reserve_nodes(int(nodes));
        for (int i = 0; i < count; ++i) b.ac.add(patterns[b.ids[i]], i);
        b.ac.build();
    }
    static long long total(const Forest& forest, std::string_view s) {
        long long answer = 0;
        for (const auto& b : forest) if (b) answer += b->ac.count(s);
        return answer;
    }
public:
    int size() const { return active; }
    bool is_active(int id) const {
        return id >= 0 && id < int(live.size()) && live[id];
    }
    int add(std::string_view s) {
        if (patterns.size() == INT_MAX || s.size() >= INT_MAX)
            throw std::length_error("DynamicAhoCorasick size");
        for (char c : s)
            if (aho_corasick_detail::Offset<siz, base>{}(c) < 0)
                throw std::out_of_range("DynamicAhoCorasick symbol");
        const int id = int(patterns.size());
        patterns.emplace_back(s);
        live.push_back(true);
        push(added, id);
        ++active;
        return id;
    }
    bool erase(int id) {
        if (!is_active(id)) return false;
        push(removed, id);
        live[id] = false;
        --active;
        return true;
    }
    long long count(std::string_view s) const {
        return active ? total(added, s) - total(removed, s) : 0;
    }
    bool contains(std::string_view s) const { return count(s) != 0; }

    // 削除済みの辞書と文字列を解放する。残った ID は変化しない。
    void compact() {
        added.clear();
        removed.clear();
        for (int i = 0; i < int(live.size()); ++i) {
            if (live[i]) push(added, i);
            else std::string().swap(patterns[i]);
        }
    }
};

#endif // DynamicAhoCorasick_HPP
