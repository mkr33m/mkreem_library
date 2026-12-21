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
    };
    using Forest = std::vector<std::optional<Block>>;
    Forest added, removed;
    std::vector<std::string> patterns;
    std::vector<bool> live;
    int active = 0;

    // 文字列数ではなく Σ(|s|+1) で階層を決め、長い文字列の再構築回数も抑える。
    void push(Forest& forest, int id) {
        std::size_t mass = patterns[id].size() + 1;
        int k = 0;
        for (auto n = mass; n > 1; n >>= 1) ++k;
        std::vector<int> ids{id};
        while (k < int(forest.size()) && forest[k]) {
            auto& b = *forest[k];
            mass += b.mass;
            ids.insert(ids.end(), b.ids.begin(), b.ids.end());
            forest[k].reset();
            ++k;
        }
        if (k >= int(forest.size())) forest.resize(k + 1);
        auto& b = forest[k].emplace();
        b.mass = mass;
        b.ids = std::move(ids);
        for (int i : b.ids) b.ac.add(patterns[i]);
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
