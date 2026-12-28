#ifndef WeightedAhoCorasick_HPP
#define WeightedAhoCorasick_HPP

#include "AhoCorasick.hpp"
#include <type_traits>
#include <iterator>

// 固定辞書の各登録に重みを与える。失敗木の部分木加算を差分の Fenwick Tree で管理。
template<int siz, int base, class T = long long>
class WeightedAhoCorasick {
    using AC = AhoCorasick<siz, base>;
    // 符号付き整数の差や最小値の符号反転も符号なしで計算する。
    using Storage = typename std::conditional_t<std::is_integral_v<T> && std::is_signed_v<T>,
                                                std::make_unsigned<T>, std::common_type<T>>::type;
#ifdef __SIZEOF_INT128__
    using U = std::conditional_t<std::is_same_v<T, __int128>, unsigned __int128, Storage>;
#else
    using U = Storage;
#endif
    template<class S, class = void>
    struct HasSize : std::false_type {};
    template<class S>
    struct HasSize<S, std::void_t<decltype(std::size_t(std::size(std::declval<const S&>())))>> : std::true_type {};

    // 更新時に ID から終端と失敗木の区間を引き直さない。無効なら左端を反転しておく。
    struct Entry {
        T weight;
        int l = 0, r = 0;
    };
    AC ac;
    std::vector<U> delta;
    std::vector<Entry> entries;
    bool built = false;

    void apply(int l, int r, U change) {
        // 0-indexed Fenwick Tree で l から初めて r 以上に進んだ節点は
        // r も覆う。そこから先は両端の差分が相殺するので更新しない。
        for (; l < r; l |= l + 1) delta[l] += change;
        const int stop = std::min(l, ac.size());
        for (; r < stop; r |= r + 1) delta[r] += U(0) - change;
    }
public:
    const AC& automaton() const { return ac; }
    int size() const { return int(entries.size()); }
    void reserve_nodes(int n) { ac.reserve_nodes(n); }
    template<class S>
    int add(const S& s, T weight = T(1)) {
        assert(!built);
        const int id = ac.add(s);
        entries.push_back({weight});
        return id;
    }
    void build() {
        assert(!built);
        ac.build();
        const int n = ac.size();
        ac.subtree_range(0);  // 登録がなくても、最初の照会に Euler Tour の構築を残さない。
        delta.resize(n);
        // 全登録の差分を書いた後、子から親へ一度ずつ集約する。
        for (int i = 0; i < size(); ++i) {
            auto [l, r] = ac.subtree_range(ac.getID(i));
            Entry& entry = entries[i];
            entry.r = r;
            if (entry.l < 0) {
                entry.l = ~l;
                continue;
            }
            entry.l = l;
            delta[l] += U(entry.weight);
            if (r < n) delta[r] += U(0) - U(entry.weight);
        }
        for (int i = 0; i < n; ++i) {
            const int p = i | (i + 1);
            if (p < n) delta[p] += delta[i];
        }
        built = true;
    }
    T weight(int id) const { return entries[id].weight; }
    bool is_enabled(int id) const { return entries[id].l >= 0; }
    void set_weight(int id, T value) {
        Entry& entry = entries[id];
        if (built && entry.l >= 0) apply(entry.l, entry.r, U(value) - U(entry.weight));
        entry.weight = value;
    }
    void add_weight(int id, T diff) { set_weight(id, T(U(entries[id].weight) + U(diff))); }
    void set_enabled(int id, bool on) {
        Entry& entry = entries[id];
        if (is_enabled(id) == on) return;
        if (built) {
            if (on) apply(~entry.l, entry.r, U(entry.weight));
            else apply(entry.l, entry.r, U(0) - U(entry.weight));
        }
        entry.l = ~entry.l;
    }
    void enable(int id) { set_enabled(id, true); }
    void disable(int id) { set_enabled(id, false); }
    T score(int v) const {
        assert(built);
        U sum = 0;
        for (int i = ac.in[v] + 1; i; i &= i - 1) sum += delta[i - 1];
        return T(sum);
    }
    template<class S>
    T count(const S& s) const {
        const auto& text = aho_corasick_detail::sequence(s);
        assert(built);
        if constexpr (HasSize<std::remove_reference_t<decltype(text)>>::value) {
            // 長い本文では各点をその都度照会せず、Fenwick Tree の前置和を一括復元する。
            const std::size_t n = std::size(text), states = delta.size();
            if (states >= 32 && n >= (states + 1) / 2 && (n >= 1024 || n / 2 >= states)) {
                std::vector<U> sums(delta.size() + 1, U(0));
                for (std::size_t i = 1; i <= delta.size(); ++i) {
                    sums[i] = sums[i & (i - 1)];
                    sums[i] += delta[i - 1];
                }
                U result = U(0);
                // 文字列なら通常の AhoCorasick と同じ分割走査を共有する。
                ac.tally(text, [&](int v) { result += sums[ac.in[v] + 1]; });
                return T(result);
            }
            // 全状態の復元が割に合わないときも、分割走査と木の照会を分ける。
            // 根を含む N+1 点を 32 点ずつ集め、最後の端数も加算する。
            if (n >= 1024) {
                U result = U(0);
                int pos[32], used = 0;
                auto flush = [&] {
                    for (int j = 0; j < used; ++j) {
                        for (int i = pos[j]; i; i &= i - 1) result += delta[i - 1];
                    }
                    used = 0;
                };
                ac.tally(text, [&](int v) {
                    pos[used++] = ac.in[v] + 1;
                    if (used == 32) flush();
                });
                flush();
                return T(result);
            }
        }
        int v = 0;
        U result = U(score(0));
        for (auto x : text) {
            v = ac.step(v, x);
            result += U(score(v));
        }
        return T(result);
    }
};

#endif // WeightedAhoCorasick_HPP
