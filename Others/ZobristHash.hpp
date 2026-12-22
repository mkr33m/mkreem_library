#ifndef ZobristHash_HPP
#define ZobristHash_HPP

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "macros.hpp"

// 各成分を独立に 2^64 で計算する。上位への桁上がりはない。
struct ZobristWord128 {
    std::uint64_t lo = 0, hi = 0;

    ZobristWord128& operator+=(ZobristWord128 b) { lo += b.lo; hi += b.hi; return *this; }
    ZobristWord128& operator-=(ZobristWord128 b) { lo -= b.lo; hi -= b.hi; return *this; }
    ZobristWord128& operator^=(ZobristWord128 b) { lo ^= b.lo; hi ^= b.hi; return *this; }
    friend ZobristWord128 operator+(ZobristWord128 a, ZobristWord128 b) { return a += b; }
    friend ZobristWord128 operator-(ZobristWord128 a, ZobristWord128 b) { return a -= b; }
    friend ZobristWord128 operator^(ZobristWord128 a, ZobristWord128 b) { return a ^= b; }
    friend ZobristWord128 operator*(ZobristWord128 a, std::uint64_t k) {
        return {a.lo * k, a.hi * k};
    }
    friend bool operator==(ZobristWord128 a, ZobristWord128 b) {
        return a.lo == b.lo && a.hi == b.hi;
    }
    friend bool operator!=(ZobristWord128 a, ZobristWord128 b) { return !(a == b); }
};

namespace zobrist_detail {
using Word = std::uint64_t;
constexpr Word step = 0x9e3779b97f4a7c15ULL;

// SplitMix64。連番の ID や位置にも使えるように混ぜる。
inline Word mix(Word x) {
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline Word random_seed() {
    static std::atomic<Word> state{[] {
        std::random_device rd;
        const Word hi = rd();
        return (hi << 32) ^ Word(rd());
    }()};
    return mix(state.fetch_add(step, std::memory_order_relaxed));
}

// 整数キー専用。削除を行わず、登録順の ID は拡張後も変わらない。
template <class T>
class IntegerIndex {
    struct Slot { T key{}; int id = -1; };
    std::vector<Slot> slots;
    Word salt;
    std::vector<int> direct;
    Word base = 0;
    std::size_t used = 0;

    std::size_t probe(T key) const {
        const std::size_t mask = slots.size() - 1;
        std::size_t p = mix(Word(key) + salt) & mask;
        while (slots[p].id >= 0 && slots[p].key != key) p = (p + 1) & mask;
        return p;
    }

public:
    explicit IntegerIndex(Word seed) : salt(mix(seed ^ step)) {}

    // 値域が狭い場合は負数を含めても直接参照できる。範囲外の追加登録だけ
    // ハッシュ表に入れる。符号付き整数の両端でも差は符号なしで求める。
    template <class It>
    bool prepare(It first, It last) {
        if (first == last) return false;
        T lo = *first, hi = lo;
        for (auto it = first; it != last; ++it) {
            T x = *it;
            lo = std::min(lo, x);
            hi = std::max(hi, x);
        }
        Word width = Word(hi) - Word(lo);
        if (width >= Word(last - first) * 2) return false;
        base = Word(lo);
        direct.assign(std::size_t(width) + 1, -1);
        return true;
    }

    void reserve(std::size_t n) {
        if (n <= slots.size() / 2) return;
        std::size_t cap = 8;
        while (cap / 2 < n) {
            if (cap > slots.max_size() / 2) throw std::length_error("Zobrist index");
            cap *= 2;
        }
        std::vector<Slot> old(cap);
        slots.swap(old);
        for (auto s : old) if (s.id >= 0) slots[probe(s.key)] = s;
    }

    int find(T key) const {
        Word offset = Word(key) - base;
        if (offset < direct.size()) return direct[offset];
        return slots.empty() ? -1 : slots[probe(key)].id;
    }

    int insert(T key, int next) {
        Word offset = Word(key) - base;
        if (offset < direct.size()) {
            auto& id = direct[offset];
            if (id < 0) {
                if (next == INT_MAX) throw std::length_error("Zobrist ID");
                id = next;
            }
            return id;
        }
        if (slots.empty()) reserve(1);
        std::size_t p = probe(key);
        if (slots[p].id >= 0) return slots[p].id;
        if (next == INT_MAX) throw std::length_error("Zobrist ID");
        if (used >= slots.size() / 2) {
            reserve(used + 1);
            p = probe(key);
        }
        slots[p] = {key, next};
        ++used;
        return next;
    }
};

// 比較だけが使える型。初期値は連続領域に置き、後から登録した分だけ木で管理。
template <class T>
struct OrderedIndex {
    std::vector<T> keys;
    std::map<T, int> extra;
    explicit OrderedIndex(Word) {}

    int find(const T& x) const {
        auto it = std::lower_bound(keys.begin(), keys.end(), x);
        if (it != keys.end() && !(x < *it)) return int(it - keys.begin());
        auto p = extra.find(x);
        return p == extra.end() ? -1 : p->second;
    }

    int insert(const T& x, int next) {
        int k = find(x);
        if (k >= 0) return k;
        if (next == INT_MAX) throw std::length_error("Zobrist ID");
        extra.emplace(x, next);
        return next;
    }
};
} // namespace zobrist_detail

// 引数を省略した旧 ZobristHash<T> の int / vector<ll> は維持する。
// 新規コードでは ZobristContext<T> (64 bit) または ZobristContext<T, 128> を使う。
template <class T, int Bits = 31>
class ZobristHash {
    static_assert(Bits == 31 || Bits == 64 || Bits == 128, "invalid Zobrist hash width");
    using Word = std::uint64_t;
    static constexpr bool integral = std::is_integral_v<T> && sizeof(T) <= sizeof(Word);
    using Index = std::conditional_t<integral, zobrist_detail::IntegerIndex<T>,
                                     zobrist_detail::OrderedIndex<T>>;

public:
    using hash_type = std::conditional_t<Bits == 128, ZobristWord128,
                      std::conditional_t<Bits == 64, Word, ll>>;
    using value_type = std::conditional_t<Bits == 31, int, hash_type>;

private:
    struct Table {
        Word seed, second;
        bool dense = false;
        Index index;
        std::vector<value_type> values;
        std::vector<unsigned> seen;
        unsigned epoch = 0;

        explicit Table(Word s) : seed(s), second(zobrist_detail::mix(s ^ 0xd1b54a32d192ed03ULL)),
                                 index(s) {}

        value_type key(Word x) const {
            const Word a = zobrist_detail::mix(seed + x);
            if constexpr (Bits == 128) return {a, zobrist_detail::mix(second + x)};
            else if constexpr (Bits == 64) return a;
            else return int(a & 0x7fffffffU);
        }

        void fill_to(std::size_t n) {
            values.reserve(n);
            while (values.size() < n)
                values.push_back(key(zobrist_detail::step * (Word(values.size()) + 1)));
        }

        unsigned next_epoch() {
            if (seen.size() < values.size()) seen.resize(values.size());
            if (++epoch == 0) {
                std::fill(seen.begin(), seen.end(), 0);
                ++epoch;
            }
            return epoch;
        }
    };
    std::shared_ptr<Table> table;
    struct Seed {};

    template <class... Ranges>
    ZobristHash(Seed, Word s, const Ranges&... ranges) : table(std::make_shared<Table>(s)) {
        auto& index = table->index;
        if constexpr (integral) {
            int n = 0;
            if constexpr (sizeof...(ranges) > 0) {
                auto add = [&](const auto& range) {
                    using It = decltype(range.begin());
                    if constexpr (std::is_base_of_v<std::random_access_iterator_tag,
                                     typename std::iterator_traits<It>::iterator_category>) {
                        auto it = range.begin();
                        const auto end = range.end();
                        if (!n && index.prepare(it, end)) {
                            for (; it != end; ++it) if (index.insert(*it, n) == n) ++n;
                            return;
                        }
                        // 少数のキーが頻出する配列で総要素数ぶんの領域を確保しない。
                        const int before = n;
                        for (int i = 0; i < 512 && it != end; ++i, ++it)
                            if (index.insert(*it, n) == n) ++n;
                        // 先頭だけが全て異なる入力でも、先読みで確保するのは最大 2^19 スロット。
                        if (!before && n >= 384)
                            index.reserve(std::min<std::size_t>(1u << 18, std::size_t(n) + (end - it)));
                        for (; it != end; ++it) if (index.insert(*it, n) == n) ++n;
                    } else {
                        for (const auto& x : range) if (index.insert(x, n) == n) ++n;
                    }
                };
                (add(ranges), ...);
            }
            table->fill_to(n);
        } else {
            auto& v = index.keys;
            (v.insert(v.end(), ranges.begin(), ranges.end()), ...);
            std::sort(v.begin(), v.end());
            v.erase(std::unique(v.begin(), v.end(), [](const T& a, const T& b) {
                return !(a < b);
            }), v.end());
            if (v.size() > INT_MAX) throw std::length_error("Zobrist ID");
            v.shrink_to_fit();
            table->fill_to(v.size());
        }
    }

    int check_id(int k) const {
        if (unsigned(k) >= unsigned(size())) throw std::out_of_range("Zobrist ID");
        return k;
    }

    enum class Mode { Set, Sum, Parity };
    template <Mode M, bool Ids, bool Prefix, class U>
    auto scan(const std::vector<U>& a) const {
        if constexpr (Bits == 31 && M == Mode::Sum)
            if (a.size() > INT_MAX) throw std::length_error("Zobrist sum");
        std::vector<hash_type> pref;
        if constexpr (Prefix) {
            pref.reserve(a.size() + 1);
            pref.emplace_back();
        }
        hash_type h{};
        unsigned epoch = 0;
        if constexpr (M == Mode::Set) epoch = table->next_epoch();
        const auto* values = table->values.data();
        auto* seen = table->seen.data();
        auto loop = [&](auto get_id, auto mask) {
            for (const auto& x : a) {
                const int k = get_id(x);
                if constexpr (M == Mode::Set) {
                    if constexpr (decltype(mask)::value) {
                        h ^= values[k] & -hash_type(seen[k] != epoch);
                        seen[k] = epoch;
                    } else if (seen[k] != epoch) {
                        seen[k] = epoch;
                        h ^= values[k];
                    }
                } else if constexpr (M == Mode::Sum) h += values[k];
                else h ^= values[k];
                if constexpr (Prefix) pref.push_back(h);
            }
        };
        auto run = [&](auto get_id) {
            if constexpr (M == Mode::Set && Bits != 128 && (Ids || integral)) {
                // 初出と再出現が混ざりやすいときだけ、分岐をマスクに置き換える。
                const std::size_t u = table->values.size();
                if (u > a.size() / 8 && (table->dense || u < a.size() - a.size() / 16))
                    return loop(get_id, std::true_type{});
            }
            loop(get_id, std::false_type{});
        };
        if constexpr (Ids) run([&](int k) { return check_id(k); });
        else if constexpr (integral) {
            if (table->dense) run([&](T x) { return dense_id(x); });
            else run([&](T x) { return check_id(table->index.find(x)); });
        } else run([&](const T& x) { return check_id(table->index.find(x)); });
        if constexpr (Prefix) return pref;
        else return h;
    }

    int dense_id(T x) const {
        if (Word(x) >= table->values.size()) throw std::out_of_range("Zobrist dense key");
        return int(x);
    }

public:
    template <class... Ranges>
    ZobristHash(const Ranges&... ranges)
        : ZobristHash(Seed{}, zobrist_detail::random_seed(), ranges...) {}

    template <class... Ranges>
    static ZobristHash from_seed(Word seed, const Ranges&... ranges) {
        return ZobristHash(Seed{}, seed, ranges...);
    }

    static ZobristHash dense(int universe, Word seed = zobrist_detail::random_seed()) {
        static_assert(integral, "dense requires an integer key");
        if (universe < 0 || (universe && Word(universe - 1) > Word(std::numeric_limits<T>::max())))
            throw std::length_error("Zobrist universe");
        auto ctx = from_seed(seed);
        ctx.table->dense = true;
        ctx.table->fill_to(universe);
        return ctx;
    }

    int size() const { return int(table->values.size()); }
    Word seed() const { return table->seed; }
    bool shares_table(const ZobristHash& other) const { return table == other.table; }

    int find_id(const T& x) const {
        if constexpr (integral) {
            if (table->dense) return Word(x) < table->values.size() ? int(x) : -1;
        }
        return table->index.find(x);
    }
    int id(const T& x) const { return check_id(find_id(x)); }
    value_type val_id(int k) const { return table->values[check_id(k)]; }
    value_type val(const T& x) const { return table->values[id(x)]; }

    // コピーしたコンテキストにも登録を反映。dense の値域は固定。
    int register_value(const T& x) {
        if (table->dense) return id(x);
        const int n = size();
        auto& v = table->values;
        if (v.size() == v.capacity()) {
            int k = find_id(x);
            if (k >= 0) return k;
            if (n == INT_MAX) throw std::length_error("Zobrist ID");
            v.reserve(v.empty() ? 8 : v.size() * 2);
        }
        int k = table->index.insert(x, n);
        if (k == n) v.push_back(table->key(zobrist_detail::step * (Word(k) + 1)));
        return k;
    }

    std::vector<int> encode(const std::vector<T>& a) const {
        std::vector<int> ids;
        ids.reserve(a.size());
        for (const auto& x : a) ids.push_back(id(x));
        return ids;
    }

    hash_type position_key(std::size_t pos, int k) const {
        return table->key(zobrist_detail::mix(Word(pos) + zobrist_detail::step) ^
                          (Word(check_id(k)) + 0xa0761d6478bd642fULL));
    }

    hash_type hash_set(const std::vector<T>& a) const { return scan<Mode::Set, false, false>(a); }
    hash_type hash_multiset(const std::vector<T>& a) const { return scan<Mode::Sum, false, false>(a); }
    hash_type hash_set_ids(const std::vector<int>& a) const { return scan<Mode::Set, true, false>(a); }
    hash_type hash_multiset_ids(const std::vector<int>& a) const { return scan<Mode::Sum, true, false>(a); }
    auto hash_pref_xor(const std::vector<T>& a) const { return scan<Mode::Set, false, true>(a); }
    auto hash_pref_sum(const std::vector<T>& a) const { return scan<Mode::Sum, false, true>(a); }
    auto hash_pref_parity(const std::vector<T>& a) const { return scan<Mode::Parity, false, true>(a); }
    auto hash_pref_xor_ids(const std::vector<int>& a) const { return scan<Mode::Set, true, true>(a); }
    auto hash_pref_sum_ids(const std::vector<int>& a) const { return scan<Mode::Sum, true, true>(a); }
    auto hash_pref_parity_ids(const std::vector<int>& a) const { return scan<Mode::Parity, true, true>(a); }
};

template <class T, int Bits = 64>
using ZobristContext = ZobristHash<T, Bits>;

// 多重集合用の累積和。異なる配列を比較する場合も同じ表を共有する。
template <class T, int Bits = 64>
class ZobristPrefix {
public:
    using context_type = ZobristContext<T, Bits>;
    using hash_type = typename context_type::hash_type;

private:
    context_type ctx;
    std::vector<hash_type> pref;
    struct Ids {};
    ZobristPrefix(const context_type& c, const std::vector<int>& a, Ids)
        : ctx(c), pref(c.hash_pref_sum_ids(a)) {}

    void check(std::size_t l, std::size_t r) const {
        if (l > r || r >= pref.size()) throw std::out_of_range("ZobristPrefix range");
    }

public:
    ZobristPrefix(const context_type& c, const std::vector<T>& a)
        : ctx(c), pref(c.hash_pref_sum(a)) {}

    static ZobristPrefix from_ids(const context_type& c, const std::vector<int>& ids) {
        return ZobristPrefix(c, ids, Ids{});
    }

    std::size_t size() const { return pref.size() - 1; }

    hash_type get(std::size_t l, std::size_t r) const {
        check(l, r);
        return pref[r] - pref[l];
    }

    bool equal(std::size_t l, std::size_t r, const ZobristPrefix& other,
               std::size_t L, std::size_t R) const {
        if (!ctx.shares_table(other.ctx))
            throw std::invalid_argument("ZobristPrefix: different contexts");
        check(l, r);
        other.check(L, R);
        return r - l == R - L && pref[r] - pref[l] == other.pref[R] - other.pref[L];
    }

    bool equal(std::size_t l, std::size_t r, std::size_t L, std::size_t R) const {
        return equal(l, r, *this, L, R);
    }
};

namespace zobrist_detail {
template <class T, int Bits, bool Multi>
class Collection {
    static_assert(Bits == 64 || Bits == 128, "use a 64 or 128 bit context");

public:
    using context_type = ZobristContext<T, Bits>;
    using hash_type = typename context_type::hash_type;

private:
    context_type ctx;
    std::vector<std::conditional_t<Multi, Word, unsigned char>> freq;
    Word total = 0;
    int distinct = 0;
    hash_type h{};

    void check(int k) const {
        if (unsigned(k) >= unsigned(ctx.size())) throw std::out_of_range("Zobrist collection ID");
    }

    void grow(int k) {
        if (std::size_t(k) >= freq.size()) freq.resize(ctx.size());
    }

public:
    explicit Collection(const context_type& c) : ctx(c), freq(c.size()) {}
    Collection(const context_type& c, const std::vector<T>& a) : Collection(c) {
        for (const auto& x : a) insert(x);
    }

    Word size() const { return total; }
    int distinct_size() const { return distinct; }
    bool empty() const { return total == 0; }
    hash_type hash() const { return h; }

    Word count_id(int k) const {
        check(k);
        return std::size_t(k) < freq.size() ? freq[k] : 0;
    }
    Word count(const T& x) const {
        int k = ctx.find_id(x);
        return k < 0 ? 0 : count_id(k);
    }
    bool contains(const T& x) const { return count(x) != 0; }
    bool contains_id(int k) const { return count_id(k) != 0; }

    // 集合では正の個数を 1 とみなす。実際に変化した場合だけ true。
    bool insert_id(int k, Word n = 1) {
        check(k);
        if (!n) return false;
        grow(k);
        if constexpr (Multi) {
            if (n > std::numeric_limits<Word>::max() - total)
                throw std::overflow_error("ZobristMultiSet size");
            distinct += freq[k] == 0;
            freq[k] += n;
            total += n;
            h += ctx.val_id(k) * n;
        } else {
            if (freq[k]) return false;
            freq[k] = 1;
            ++distinct;
            ++total;
            h ^= ctx.val_id(k);
        }
        return true;
    }
    bool insert(const T& x, Word n = 1) { return insert_id(ctx.id(x), n); }

    // 要求数に満たなければ状態は変えない。
    bool erase_id(int k, Word n = 1) {
        if constexpr (!Multi) n = n != 0;
        if (count_id(k) < n || !n) return false;
        freq[k] -= n;
        total -= n;
        distinct -= freq[k] == 0;
        if constexpr (Multi) h -= ctx.val_id(k) * n;
        else h ^= ctx.val_id(k);
        return true;
    }
    bool erase(const T& x, Word n = 1) {
        int k = ctx.find_id(x);
        return k >= 0 && erase_id(k, n);
    }

    bool replace_id(int a, int b, Word n = 1) {
        check(a);
        check(b);
        if (a == b || !n) return false;
        if constexpr (!Multi) n = 1;
        if (count_id(a) < n) return false;
        grow(b);
        erase_id(a, n);
        insert_id(b, n);
        return true;
    }
    bool replace(const T& a, const T& b, Word n = 1) {
        return replace_id(ctx.id(a), ctx.id(b), n);
    }

    void clear() {
        std::fill(freq.begin(), freq.end(), 0);
        total = 0;
        distinct = 0;
        h = {};
    }
};
} // namespace zobrist_detail

template <class T, int Bits = 64>
using ZobristSet = zobrist_detail::Collection<T, Bits, false>;

template <class T, int Bits = 64>
using ZobristMultiSet = zobrist_detail::Collection<T, Bits, true>;

#include "detail/zobrist_queries.hpp"
#endif // ZobristHash_HPP
