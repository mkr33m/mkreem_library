#ifndef Debug_HPP
#define Debug_HPP

// 提出時はデバッグ式を構文解析・評価せず、出力用の大域オブジェクトも持たない。
#ifndef LOCAL
namespace debug {
template<class T> inline bool set_file(const T&) { return false; }
template<class T> inline void set_output(T&) {}
inline void set_color(bool) {}
inline void set_show_line(bool) {}
inline void set_show_file(bool) {}
inline void set_show_function(bool) {}
inline void set_precision(int) {}
inline void set_symbolic(bool) {}
inline void set_expand_adapters(bool) {}
inline void set_max_elements(decltype(sizeof(0))) {}
inline void set_max_chars(decltype(sizeof(0))) {}
inline void set_max_depth(decltype(sizeof(0))) {}
inline void set_width(decltype(sizeof(0))) {}
} // namespace debug
inline void Initialize_DebugOutput() {}
#define debug(...) do {} while (false)
#define debug_if(...) debug()
#define debug_once(...) debug()
#define debug_first(...) debug()
#define debug_every(...) debug()
#define debug_scope(...) debug()
#define debug_line(...) debug()
#define debug_msg(...) debug()
#define debug_grid(...) debug()
#define debug_index(...) debug()
#define debug_slice(...) debug()
#define debug_graph(...) debug()
#define debug_tree(...) debug()
#define debug_groups(...) debug()
#define debug_bits(...) debug()
#define debug_diff(...) debug()
#define debug_diff_first(...) debug()
#define debug_assert(...) debug()
#define debug_assert_eq(...) debug()
#define debug_time(...) debug()
#define debug_timer(...) debug()
#define DEBUG_FIELDS(...)
#else

// macros.hpp の all(x) が std::bitset::all() を置換しないようにする。
#pragma push_macro("all")
#undef all
#include <algorithm>
#include <array>
#include <bitset>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <stack>
#include <streambuf>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
#pragma pop_macro("all")

inline std::ofstream debug_outfile;
inline std::ostream* debug_out = &std::cout;

namespace debug {
namespace detail {
struct Options {
    bool color = false, show_line = true, show_file = false, show_function = false;
    bool symbolic = true, expand_adapters = false;
    int precision = 12;
    std::size_t max_elements = 64, max_chars = 16384, max_depth = 12, width = 120;
};
inline Options& options() {
    static Options opt;
    return opt;
}
} // namespace detail

inline void set_output(std::ostream& out) { debug_out = &out; }
inline bool set_file(const std::string& path) {
    if (debug_outfile.is_open()) debug_outfile.flush();
    std::ofstream next(path);
    if (!next) return false;
    debug_outfile = std::move(next);
    set_output(debug_outfile);
    return true;
}
inline void set_color(bool b) { detail::options().color = b; }
inline void set_show_line(bool b) { detail::options().show_line = b; }
inline void set_show_file(bool b) { detail::options().show_file = b; }
inline void set_show_function(bool b) { detail::options().show_function = b; }
inline void set_precision(int n) { detail::options().precision = std::clamp(n, 1, 100); }
inline void set_symbolic(bool b) { detail::options().symbolic = b; }
inline void set_expand_adapters(bool b) { detail::options().expand_adapters = b; }
inline void set_max_elements(std::size_t n) { detail::options().max_elements = n; }
inline void set_max_chars(std::size_t n) { detail::options().max_chars = n; }
inline void set_max_depth(std::size_t n) { detail::options().max_depth = n; }
inline void set_width(std::size_t n) { detail::options().width = n; }

namespace detail {
using SV = std::string_view;

// 1 回分をバッファして最後にまとめて書く。ユーザー定義の << にも同じ上限を適用。
struct Writer {
    std::string data;
    bool colored, clipped = false, active = false;
    std::size_t column = 0;
    explicit Writer(bool allow_color = true)
        : colored(allow_color && options().color && debug_out != &debug_outfile) {}

    std::size_t remaining() const {
        return std::max(options().max_chars, data.size()) - data.size();
    }
    bool full() const { return clipped || !remaining(); }
    Writer& operator<<(SV s) {
        if (s.size() > remaining()) {
            clipped = true;
            s = s.substr(0, remaining());
        }
        if (!s.empty()) {
            data.append(s.data(), s.size());
            auto pos = s.rfind('\n');
            column = pos == SV::npos ? column + s.size() : s.size() - pos - 1;
        }
        return *this;
    }
    Writer& operator<<(char c) {
        if (full()) clipped = true;
        else {
            data.push_back(c);
            column = c == '\n' ? 0 : column + 1;
        }
        return *this;
    }
    void plain(const char* s, std::size_t len) {
        if (len > remaining()) { clipped = true; len = remaining(); }
        data.append(s, len);
        column += len;
    }
    template<class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
    Writer& operator<<(T n) {
        char buf[48];
        auto last = std::to_chars(buf, buf + sizeof(buf), +n).ptr;
        plain(buf, last - buf);
        return *this;
    }
    void color(int code) {
        if (!colored || remaining() < 12) return;
        auto prev = column;
        *this << "\033[" << code << 'm';
        column = prev;
        active = true;
    }
    void reset() {
        if (!active) return;
        data += "\033[0m";
        active = false;
    }
    void finish() {
        reset();
        if (data.size() > options().max_chars || clipped) {
            auto n = options().max_chars;
            // ANSI 列を途中で切らず、必要なときは末尾でリセットする。
            if (colored && n >= 7) {
                data.resize(std::min(n - 7, data.size()));
                data += "\033[0m...";
            } else {
                auto k = std::min<std::size_t>(3, n);
                data.resize(std::min(n - k, data.size()));
                data.append(k, '.');
            }
        }
    }
    template<class T> void stream(const T& x) {
        struct Buffer : std::streambuf {
            Writer& dst;
            explicit Buffer(Writer& w) : dst(w) {}
            int_type overflow(int_type c) override {
                if (traits_type::eq_int_type(c, traits_type::eof())) return traits_type::not_eof(c);
                if (dst.full()) { dst.clipped = true; return traits_type::eof(); }
                dst << traits_type::to_char_type(c);
                return c;
            }
            std::streamsize xsputn(const char* s, std::streamsize n) override {
                dst << SV(s, static_cast<std::size_t>(n));
                return n;
            }
        } buf(*this);
        std::ostream os(&buf);
        os.precision(options().precision);
        os << x;
    }
    void flush(bool newline = true) {
        finish();
        if (newline) data += '\n';
        if (debug_out) debug_out->write(data.data(), static_cast<std::streamsize>(data.size()));
    }
};

template<class T> void render(Writer&, const T&, std::size_t depth = 0);
template<class T> std::string repr(const T& x, std::size_t depth = 0) {
    Writer w(false);
    render(w, x, depth);
    w.finish();
    return std::move(w.data);
}

// 表示用のヘッダーに各ライブラリを読み込ませず、公開インターフェースだけを使う。
namespace views {
    template<class T, template<class> class Probe, class = void>
    inline constexpr bool has = false;
    template<class T, template<class> class Probe>
    inline constexpr bool has<T, Probe, std::void_t<Probe<T>>> = true;

    template<class T> using Ref = const T&;
    template<class T> using GridLike = decltype(std::declval<Ref<T>>().height(),
        std::declval<Ref<T>>().width(), std::declval<Ref<T>>()(0, 0));
    template<class T> using MatrixLike = decltype(std::declval<Ref<T>>().rows(),
        std::declval<Ref<T>>().cols(), std::declval<Ref<T>>()(0, 0));
    template<class T> using SegtreeLike = decltype(std::declval<Ref<T>>().size(),
        std::declval<Ref<T>>().get(0), std::declval<Ref<T>>().prod(0, 0),
        std::declval<Ref<T>>().all_prod());
    template<class T> using GraphLike = decltype(std::declval<Ref<T>>().size(),
        std::declval<Ref<T>>().is_weighted, std::declval<Ref<T>>()[0][0].to);
    template<class T> using Rooted = decltype(std::declval<Ref<T>>().get_root());
    template<class T> using UnionFindLike = decltype(std::declval<Ref<T>>().component_count(),
        std::declval<T&>().groups(), std::declval<T&>().root(0));
    template<class T> using Transitions = typename decltype(std::declval<typename T::SafeTransitions>().next)::value_type;
    template<class T> using AhoLike = decltype(std::tuple_size<Transitions<T>>::value,
        std::declval<Ref<T>>().size(), std::declval<Ref<T>>().id_count(),
        std::declval<Ref<T>>().failure_link(0), std::declval<Ref<T>>().get_cnt(0),
        std::declval<Ref<T>>().to(0, 0));
    template<class T> using RollingHashLike = decltype(std::declval<Ref<T>>().size(),
        std::declval<Ref<T>>().all_hash(), std::declval<Ref<T>>().context());
    template<class T> using EdgeLike = decltype(std::declval<Ref<T>>().to);
    template<class T> using EdgePair = decltype(std::declval<Ref<T>>().first, std::declval<Ref<T>>().second);
    template<class T> using EdgeCost = decltype(std::declval<Ref<T>>().cost);
    template<class T> using EdgeId = decltype(std::declval<Ref<T>>().id);

    inline std::size_t limit(const Writer& w) {
        return std::min(options().max_elements, w.remaining());
    }

    template<class T>
    void indexed(Writer& w, const T& x, std::size_t l, std::size_t r, std::size_t depth) {
        w << '[';
        for (std::size_t i = l; i < r && !w.full(); ++i) {
            if (i > l) w << ", ";
            if (i - l >= options().max_elements) { w << "..."; break; }
            w << i << ": ";
            if constexpr (has<T, SegtreeLike>) render(w, x.get(int(i)), depth + 1);
            else render(w, x[i], depth + 1);
        }
        w << ']';
    }

    template<class T>
    std::size_t height(const T& x) {
        if constexpr (has<T, GridLike>) return x.height();
        else if constexpr (has<T, MatrixLike>) return x.rows();
        else return std::size(x);
    }

    template<class T>
    std::size_t width(const T& x, std::size_t i) {
        if constexpr (has<T, GridLike>) return x.width();
        else if constexpr (has<T, MatrixLike>) return x.cols();
        else return std::size(x[i]);
    }

    template<class T>
    decltype(auto) cell(const T& x, std::size_t i, std::size_t j) {
        if constexpr (has<T, GridLike> || has<T, MatrixLike>) return x(int(i), int(j));
        else return x[i][j];
    }

    // 表示対象の行・列だけを整形する。不揃いな行は個別に切り詰める。
    template<class T>
    void grid(Writer& w, const T& x, std::size_t r1, std::size_t r2,
              std::size_t c1, std::size_t c2, std::size_t depth) {
        if constexpr (has<T, GridLike> || has<T, MatrixLike>)
            w << height(x) << 'x' << width(x, 0);
        w << '\n';
        r2 = std::min(r2, height(x));
        if (r1 >= r2 || c1 >= c2) { w << "[]"; return; }
        const auto cap = limit(w);
        auto budget = w.remaining();
        std::vector<std::vector<std::string>> rows;
        std::vector<std::size_t> widths;
        bool more_cols = false;
        for (auto i = r1; i < r2 && i - r1 < cap && budget; ++i) {
            auto& row = rows.emplace_back();
            --budget;
            const auto end = std::min(c2, width(x, i));
            auto j = c1;
            for (; j < end && j - c1 < cap && budget; ++j) {
                auto& s = row.emplace_back(repr(cell(x, i, j), depth + 1));
                budget -= std::min(budget, s.size() + 1);
                if (widths.size() == j - c1) widths.push_back(std::to_string(j).size());
                widths[j - c1] = std::max(widths[j - c1], s.size());
            }
            more_cols |= j < end;
        }
        if (widths.empty() && rows.size() == r2 - r1 && !more_cols) {
            w << "[]";
            return;
        }
        auto pad = [&](std::size_t n) {
            for (; n && !w.full(); --n) w << ' ';
        };
        auto label = [&](std::size_t n, std::size_t span) {
            const auto s = std::to_string(n);
            pad(span - s.size());
            w << s;
        };
        const auto digits = std::to_string(r2 - 1).size();
        pad(digits);
        w << " |";
        for (std::size_t j = 0; j < widths.size() && !w.full(); ++j)
            label(c1 + j, widths[j] + 1);
        if (more_cols) w << " ...";
        for (std::size_t i = 0; i < rows.size() && !w.full(); ++i) {
            w << '\n';
            label(r1 + i, digits);
            w << " |";
            for (std::size_t j = 0; j < rows[i].size() && !w.full(); ++j) {
                pad(1 + widths[j] - rows[i][j].size());
                w << rows[i][j];
            }
            if (c1 + rows[i].size() < std::min(c2, width(x, r1 + i))) w << " ...";
        }
        if (rows.size() < r2 - r1) w << "\n...";
    }

    template<class Test>
    void bits(Writer& w, std::size_t n, Test test) {
        w << "0b";
        std::size_t count = 0;
        for (auto i = n; i && !w.full(); --i) {
            const bool on = test(i - 1);
            count += on;
            w << (on ? '1' : '0');
        }
        w << " (popcount=" << count << ", set=[";
        std::size_t k = 0;
        for (std::size_t i = 0; i < n && k < count && !w.full(); ++i) {
            if (!test(i)) continue;
            if (k) w << ", ";
            if (k++ >= options().max_elements) { w << "..."; break; }
            w << i;
        }
        w << "])";
    }

    template<class E>
    auto target(const E& e) {
        if constexpr (has<E, EdgeLike>) return e.to;
        else if constexpr (has<E, EdgePair>) return e.first;
        else return e;
    }

    template<class E>
    void edge(Writer& w, const E& e, bool weighted, bool ids, std::size_t depth) {
        render(w, target(e), depth + 1);
        if (weighted) {
            if constexpr (has<E, EdgeCost>) {
                w << '(';
                render(w, e.cost, depth + 1);
                w << ')';
            } else if constexpr (has<E, EdgePair>) {
                w << '(';
                render(w, e.second, depth + 1);
                w << ')';
            }
        }
        if constexpr (has<E, EdgeId>) if (ids) w << '#' << e.id;
    }

    template<class T>
    void graph(Writer& w, const T& x, bool weighted, bool ids, std::size_t depth) {
        const std::size_t n = std::size(x);
        if (!n) w << "[]";
        for (std::size_t v = 0; v < n && !w.full(); ++v) {
            if (v) w << '\n';
            if (v >= options().max_elements) { w << "..."; break; }
            w << v << " -> ";
            std::size_t k = 0;
            for (const auto& e : x[v]) {
                if (w.full()) return;
                if (k) w << ", ";
                if (k++ >= options().max_elements) { w << "..."; break; }
                edge(w, e, weighted, ids, depth);
            }
            if (!k) w << "[]";
        }
    }

    // 親配列の構築は不要。閉路や多重辺があっても、到達した各頂点を一度だけ出す。
    template<class T>
    void rooted(Writer& w, const T& x, int root) {
        const std::size_t n = std::size(x);
        if (!n) { w << "[]"; return; }
        if (root < 0 || std::size_t(root) >= n) { w << "<invalid root>"; return; }
        const auto cap = limit(w);
        if (!cap) { w << "..."; return; }
        struct Frame { std::size_t v, next; };
        std::vector<Frame> stack{{std::size_t(root), 0}};
        std::unordered_set<std::size_t> seen{std::size_t(root)};
        w << root;
        while (!stack.empty() && !w.full()) {
            auto& f = stack.back();
            const auto& adj = x[f.v];
            if (f.next == std::size(adj)) { stack.pop_back(); continue; }
            if (f.next >= cap) { w << "\n..."; break; }
            const auto v = static_cast<std::size_t>(target(adj[f.next++]));
            if (v >= n || seen.count(v)) continue;
            if (seen.size() == cap) { w << "\n..."; break; }
            seen.insert(v);
            w << '\n';
            for (std::size_t i = 0; i < stack.size() && !w.full(); ++i) w << "  ";
            w << v;
            stack.push_back({v, 0});
        }
    }

    template<class T>
    void segments(Writer& w, const T& x) {
        const std::size_t n = x.size();
        if (!n) { w << "[]"; return; }
        std::size_t span = 1;
        while (span < n) span *= 2;
        std::size_t k = 0;
        for (; span && !w.full(); span /= 2) {
            for (std::size_t l = 0; l < n && !w.full(); l += span) {
                if (k) w << (l == 0 ? "\n" : " | ");
                if (k++ >= options().max_elements) { w << "..."; return; }
                const auto r = std::min(n, l + span);
                w << '[' << l << ", " << r << ") = ";
                render(w, x.prod(int(l), int(r)), 1);
            }
        }
    }

    template<class T>
    void aho(Writer& w, const T& x) {
        constexpr auto sigma = std::tuple_size<Transitions<T>>::value;
        w << "AhoCorasick(states=" << x.size() << ", ids=" << x.id_count() << ')';
        for (int v = 0; v < x.size() && !w.full(); ++v) {
            if (std::size_t(v) >= options().max_elements) { w << "\n..."; break; }
            w << '\n' << v << ": fail=" << x.failure_link(v) << ", count=" << x.get_cnt(v) << ", to=[";
            for (std::size_t c = 0; c < sigma && !w.full(); ++c) {
                if (c) w << ", ";
                if (c >= options().max_elements) { w << "..."; break; }
                w << x.to(v, int(c));
            }
            w << ']';
        }
    }
} // namespace views

template<class T>
void view_grid(Writer& w, const T& x, int r1, int r2, int c1, int c2) {
    views::grid(w, x, std::max(0, r1), std::max(0, r2), std::max(0, c1), std::max(0, c2), 0);
}

template<class T>
void view_grid(Writer& w, const T& x) {
    views::grid(w, x, 0, views::height(x), 0, std::size_t(-1), 0);
}

template<class T>
void view_index(Writer& w, const T& x) {
    views::indexed(w, x, 0, std::size(x), 0);
}

template<class T>
void view_slice(Writer& w, const T& x, int l, int r) {
    views::indexed(w, x, std::max(0, l), std::min<std::size_t>(std::size(x), std::max(0, r)), 0);
}

template<class T>
void view_bits(Writer& w, const T& x, int n = int(sizeof(T) * 8)) {
#ifdef __SIZEOF_INT128__
    using Wide = __uint128_t;
#else
    using Wide = unsigned long long;
#endif
    static_assert(std::numeric_limits<T>::is_integer && sizeof(T) <= sizeof(Wide), "expected an integer");
    const auto value = static_cast<Wide>(x);
    views::bits(w, std::clamp(n, 0, int(sizeof(T) * 8)), [&](std::size_t i) {
        return (value >> i) & 1;
    });
}

template<std::size_t N>
void view_bits(Writer& w, const std::bitset<N>& x, int n = std::numeric_limits<int>::max()) {
    views::bits(w, std::min<std::size_t>(N, std::max(0, n)), [&](std::size_t i) { return x[i]; });
}

template<class T>
void view_graph(Writer& w, const T& x, bool weighted = true, bool ids = false) {
    views::graph(w, x, weighted, ids, 0);
}

template<class T>
void view_tree(Writer& w, const T& x, int root) {
    views::rooted(w, x, root);
}

template<class T>
void view_tree(Writer& w, const T& x) {
    if constexpr (views::has<T, views::SegtreeLike>) views::segments(w, x);
    else if constexpr (views::has<T, views::Rooted>) views::rooted(w, x, x.get_root());
    else views::rooted(w, x, 0);
}

// groups() は経路圧縮する。明示的に要求されたときだけコピー上で実行する。
template<class T>
void view_groups(Writer& w, const T& x) {
    if (w.full()) return;
    T copy(x);
    render(w, copy.groups(), 0);
}

template<class T>
constexpr bool has_special() {
    return views::has<T, views::GridLike> || views::has<T, views::MatrixLike>
        || views::has<T, views::SegtreeLike> || views::has<T, views::GraphLike>
        || views::has<T, views::UnionFindLike> || views::has<T, views::AhoLike>
        || views::has<T, views::RollingHashLike>;
}

template<class T>
void special(Writer& w, const T& x, std::size_t depth) {
    if constexpr (views::has<T, views::GridLike> || views::has<T, views::MatrixLike>) {
        views::grid(w, x, 0, views::height(x), 0, std::size_t(-1), depth);
    } else if constexpr (views::has<T, views::SegtreeLike>) {
        w << "Segtree(size=" << x.size() << ", all_prod=";
        render(w, x.all_prod(), depth + 1);
        w << ", leaves=";
        views::indexed(w, x, 0, x.size(), depth);
        w << ')';
    } else if constexpr (views::has<T, views::GraphLike>) {
        if constexpr (views::has<T, views::Rooted>) views::rooted(w, x, x.get_root());
        else views::graph(w, x, x.is_weighted, false, depth);
    } else if constexpr (views::has<T, views::UnionFindLike>) {
        w << "UnionFind(components=" << x.component_count() << ')';
    } else if constexpr (views::has<T, views::AhoLike>) {
        views::aho(w, x);
    } else if constexpr (views::has<T, views::RollingHashLike>) {
        w << "RollingHash(size=" << x.size() << ", hash=";
        render(w, x.all_hash(), depth + 1);
        w << ')';
    }
}

inline void render_quoted(Writer& w, const char* data, std::size_t n,
                          char quote, bool c_string = false) {
    w.color(32);
    w << quote;
    for (std::size_t i = 0; i < n && !w.full(); ++i) {
        const unsigned char c = static_cast<unsigned char>(data[i]);
        if (c_string && c == 0) break;
        if (c == quote || c == '\\') {
            w << '\\' << static_cast<char>(c);
        } else if (c == '\n') w << "\\n";
        else if (c == '\r') w << "\\r";
        else if (c == '\t') w << "\\t";
        else if (c == '\0') w << "\\0";
        else if (c < 32 || c == 127) {
            constexpr char hex[] = "0123456789abcdef";
            w << "\\x" << hex[c >> 4] << hex[c & 15];
        } else w << static_cast<char>(c);
    }
    w << quote;
    w.reset();
}

// INT128.hpp のインクルード順に依存させない。最小値の絶対値も符号なしで取る。
template<class T>
constexpr auto magnitude_of(T x) {
    constexpr bool wide = std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>;
    using U = std::conditional_t<wide, __uint128_t, unsigned long long>;
    auto n = static_cast<U>(x);
    if constexpr (std::is_signed_v<T> || std::is_same_v<T, __int128_t>)
        if (x < 0) return U(0) - n;
    return n;
}

template<class T>
constexpr const char* infinity_name(T x) {
    auto n = magnitude_of(x);
    if (n == 1000390039ULL) return "INF";
    if (n == 1000000039000000039ULL) return "LLINF";
    return nullptr;
}

template<class T>
void render_integer(Writer& w, T x) {
    constexpr bool wide = std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>;
    bool negative = false;
    if constexpr (std::is_signed_v<T> || std::is_same_v<T, __int128_t>) negative = x < 0;
    if (auto name = options().symbolic ? infinity_name(x) : nullptr) {
        w.color(31);
        if (negative) w << '-';
        w << name;
    } else {
        w.color(33);
        if constexpr (wide) {
            auto magnitude = magnitude_of(x);
            char buf[40];
            char* end = buf + sizeof(buf);
            char* p = end;
            do {
                *--p = static_cast<char>('0' + magnitude % 10);
                magnitude /= 10;
            } while (magnitude);
            if (negative) *--p = '-';
            w << std::string_view(p, static_cast<std::size_t>(end - p));
        } else w << +x;
    }
    w.reset();
}

template<class T, class = void> struct RenderFields : std::false_type {};
template<class T> struct RenderFields<T, std::void_t<decltype(
    std::declval<const T&>().mkreem_debug_fields(std::declval<Writer&>(), std::size_t{}))>>
    : std::true_type {};
template<class T, class = void> struct RenderMint : std::false_type {};
template<class T> struct RenderMint<T, std::void_t<decltype(T::mod()),
    decltype(std::declval<const T&>().val())>>
    : std::is_integral<std::decay_t<decltype(std::declval<const T&>().val())>> {};
template<class T, class = void> struct RenderStreamable : std::false_type {};
template<class T> struct RenderStreamable<T, std::void_t<decltype(
    std::declval<std::ostream&>() << std::declval<const T&>())>> : std::true_type {};

namespace render_range {
    using std::begin;
    using std::end;
    template<class T, class = void> struct Iterable : std::false_type {};
    template<class T> struct Iterable<T, std::void_t<decltype(begin(std::declval<const T&>())),
        decltype(end(std::declval<const T&>()))>> : std::true_type {};
    template<class T, class = void> struct Sized : std::false_type {};
    template<class T> struct Sized<T, std::void_t<decltype(
        static_cast<std::size_t>(std::size(std::declval<const T&>())))>> : std::true_type {};
    template<class T, class = void> struct Associative : std::false_type {};
    template<class T> struct Associative<T, std::void_t<typename T::key_type>> : std::true_type {};
    template<class T, class = void> struct Mapped : std::false_type {};
    template<class T> struct Mapped<T, std::void_t<typename T::mapped_type,
        decltype((*begin(std::declval<const T&>())).first),
        decltype((*begin(std::declval<const T&>())).second)>> : std::true_type {};
    template<class It, class = void> struct Bidirectional : std::false_type {};
    template<class It> struct Bidirectional<It, std::void_t<typename std::iterator_traits<It>::iterator_category>>
        : std::is_base_of<std::bidirectional_iterator_tag, typename std::iterator_traits<It>::iterator_category> {};

    // 双方向かつサイズ既知なら先頭と末尾を表示する。途中の要素は走査しない。
    template<bool Map = false, class It, class End>
    void sequence(Writer& w, It it, End last, std::size_t depth, bool braces,
                  std::optional<std::size_t> n) {
        w << (braces ? '{' : '[');
        const auto limit = options().max_elements;
        std::size_t tail = 0;
        constexpr bool reversible = std::is_same_v<It, End> && Bidirectional<It>::value;
        if constexpr (reversible) {
            if (n && *n > limit) tail = limit / 2;
        }
        auto item = [&](const auto& v) {
            if constexpr (Map) {
                render(w, v.first, depth + 1);
                w << ": ";
                render(w, v.second, depth + 1);
            } else render(w, v, depth + 1);
        };
        std::size_t count = 0;
        for (; count < limit - tail && !w.full() && it != last; ++count, ++it) {
            if (count) w.plain(", ", 2);
            item(*it);
        }
        const bool omitted = !w.full() && it != last;
        if (omitted) {
            if (count) w << ", ";
            w << "...";
            if constexpr (reversible) {
                auto suffix = last;
                for (std::size_t i = 0; i < tail; ++i) --suffix;
                for (; !w.full() && suffix != last; ++suffix) {
                    w << ", ";
                    item(*suffix);
                }
            }
        }
        w << (braces ? '}' : ']');
        if (omitted && n) w << " (size=" << *n << ')';
    }

    // 短い整数列は 1 度だけ追記する。符号付き 64 bit の最小値も 20 文字以内。
    template<class T>
    bool fast(Writer&, const T&, std::size_t) { return false; }
    template<class I, class A>
    bool fast(Writer& w, const std::vector<I, A>& v, std::size_t depth) {
        if constexpr (std::is_integral_v<I> && sizeof(I) >= 4 && sizeof(I) <= 8) {
            const auto n = v.size();
            if (n < 4 || n > 64 || n > options().max_elements || depth + 1 >= options().max_depth ||
                w.colored || w.remaining() < n * 22 + 2) return false;
            char buf[64 * 22 + 2];
            auto p = buf;
            *p++ = '[';
            for (auto x : v) {
                if (options().symbolic && infinity_name(x)) return false;
                if (p != buf + 1) { *p++ = ','; *p++ = ' '; }
                p = std::to_chars(p, p + 20, +x).ptr;
            }
            *p++ = ']';
            const auto len = static_cast<std::size_t>(p - buf);
            if (w.data.capacity() < w.data.size() + len + 1) w.data.reserve(w.data.size() + len + 1);
            w.data.append(buf, len);
            w.column += len;
            return true;
        }
        return false;
    }

    template<class T>
    void print(Writer& w, const T& x, std::size_t depth) {
        if (fast(w, x, depth)) return;
        std::optional<std::size_t> n;
        if constexpr (Sized<T>::value) n = static_cast<std::size_t>(std::size(x));
        sequence<Mapped<T>::value>(w, begin(x), end(x), depth, Associative<T>::value, n);
    }
} // namespace render_range

// 標準アダプタの protected メンバへのポインタを派生クラスで取得する。
// 実体のダウンキャストも要素のコピーも不要。
template<class A>
struct RenderAdapter : A {
    static const auto& data(const A& a) { return a.*&RenderAdapter::c; }
    static auto compare(const A& a) { return a.*&RenderAdapter::comp; }
};

template<class T, class Container>
void render_extra(Writer& w, const std::stack<T, Container>& a, std::size_t depth) {
    w << "stack";
    if (options().expand_adapters) {
        const auto& c = RenderAdapter<std::stack<T, Container>>::data(a);
        render_range::sequence(w, c.rbegin(), c.rend(), depth, false, a.size());
    } else {
        w << "(size=" << a.size();
        if (!a.empty()) {
            w << ", top=";
            render(w, a.top(), depth + 1);
        }
        w << ')';
    }
}

template<class T, class Container>
void render_extra(Writer& w, const std::queue<T, Container>& a, std::size_t depth) {
    w << "queue";
    if (options().expand_adapters) {
        const auto& c = RenderAdapter<std::queue<T, Container>>::data(a);
        render_range::sequence(w, c.begin(), c.end(), depth, false, a.size());
    } else {
        w << "(size=" << a.size();
        if (!a.empty()) {
            w << ", front=";
            render(w, a.front(), depth + 1);
            w << ", back=";
            render(w, a.back(), depth + 1);
        }
        w << ')';
    }
}

template<class T, class Container, class Compare>
void render_extra(Writer& w, const std::priority_queue<T, Container, Compare>& a, std::size_t depth) {
    w << "priority_queue";
    if (!options().expand_adapters) {
        w << "(size=" << a.size();
        if (!a.empty()) {
            w << ", top=";
            render(w, a.top(), depth + 1);
        }
        w << ')';
        return;
    }
    // 未表示の各部分木の根だけを候補にして、上位 k 件を O(k log(k+1)) で取り出す。
    using Access = RenderAdapter<std::priority_queue<T, Container, Compare>>;
    const auto& c = Access::data(a);
    auto cmp = Access::compare(a);
    auto lower = [&](std::size_t i, std::size_t j) { return cmp(c[i], c[j]); };
    std::priority_queue<std::size_t, std::vector<std::size_t>, decltype(lower)> pending(lower);
    if (!a.empty()) pending.push(0);
    w << '[';
    std::size_t count = 0;
    while (!pending.empty() && count < options().max_elements && !w.full()) {
        const auto i = pending.top();
        pending.pop();
        if (count++) w << ", ";
        render(w, c[i], depth + 1);
        if (i < c.size() / 2) {
            pending.push(2 * i + 1);
            if (2 * i + 2 < c.size()) pending.push(2 * i + 2);
        }
    }
    if (!pending.empty()) w << (count ? ", ..." : "...");
    w << ']';
    if (!pending.empty()) w << " (size=" << a.size() << ')';
}

template<class T>
void render_tuple(Writer& w, const T& x, std::size_t depth) {
    w << '(';
    std::apply([&](const auto&... v) {
        [[maybe_unused]] std::size_t i = 0;
        ((w << (i++ ? ", " : ""), render(w, v, depth + 1)), ...);
    }, x);
    w << ')';
}

template<class... Ts>
void render_extra(Writer& w, const std::tuple<Ts...>& x, std::size_t depth) {
    render_tuple(w, x, depth);
}
template<class T, class U>
void render_extra(Writer& w, const std::pair<T, U>& x, std::size_t depth) {
    render_tuple(w, x, depth);
}
template<class T>
void render_extra(Writer& w, const std::optional<T>& x, std::size_t depth) {
    if (!x) w << "nullopt";
    else {
        w << "optional(";
        render(w, *x, depth + 1);
        w << ')';
    }
}
template<class... Ts>
void render_extra(Writer& w, const std::variant<Ts...>& x, std::size_t depth) {
    if (x.valueless_by_exception()) w << "valueless_by_exception";
    else {
        w << "variant<" << x.index() << ">(";
        std::visit([&](const auto& v) { render(w, v, depth + 1); }, x);
        w << ')';
    }
}
template<std::size_t N>
void render_extra(Writer& w, const std::bitset<N>& x, std::size_t) {
    w.color(33);
    for (std::size_t i = N; i && !w.full(); --i) w << (x[i - 1] ? '1' : '0');
    w.reset();
}
template<class T>
void render_extra(Writer& w, const std::reference_wrapper<T>& x, std::size_t depth) {
    render(w, x.get(), depth + 1);
}
template<class T>
void render_extra(Writer& w, const T& x, std::size_t depth) {
    if constexpr (has_special<T>()) special(w, x, depth);
    else if constexpr (RenderStreamable<T>::value) w.stream(x);
    else if constexpr (std::is_enum_v<T>) render_integer(w, static_cast<std::underlying_type_t<T>>(x));
    else w << "<unprintable>";
}

template<class T>
void render(Writer& w, const T& x, std::size_t depth) {
    if (w.full()) return;
    if (depth >= options().max_depth) {
        w << "...";
        return;
    }
    using U = std::remove_cv_t<T>;
    if constexpr (RenderFields<U>::value) x.mkreem_debug_fields(w, depth);
    else if constexpr (std::is_same_v<U, bool> || std::is_same_v<U, std::vector<bool>::reference>) {
        w.color(33);
        w << (x ? "true" : "false");
        w.reset();
    } else if constexpr (std::is_same_v<U, char>) {
        const char c = x;
        render_quoted(w, &c, 1, '\'');
    } else if constexpr (std::is_integral_v<U> || std::is_same_v<U, __int128_t> || std::is_same_v<U, __uint128_t>) {
        render_integer(w, x);
    } else if constexpr (std::is_floating_point_v<U>) {
        w.color(std::isfinite(x) ? 33 : 31);
        w.stream(x);
        w.reset();
    } else if constexpr (std::is_same_v<U, std::nullptr_t>) w << "nullptr";
    else if constexpr (std::is_same_v<U, std::nullopt_t>) w << "nullopt";
    else if constexpr (std::is_same_v<U, std::monostate>) w << "monostate";
    else if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) {
        render_quoted(w, x.data(), x.size(), '"');
    } else if constexpr (std::is_array_v<T> && std::is_same_v<std::remove_extent_t<T>, char>) {
        render_quoted(w, x, std::extent_v<T>, '"', true);
    } else if constexpr (std::is_pointer_v<U>) {
        if (!x) w << "nullptr";
        else if constexpr (std::is_same_v<U, char*> || std::is_same_v<U, const char*>) {
            render_quoted(w, x, std::numeric_limits<std::size_t>::max(), '"', true);
        } else if constexpr (std::is_function_v<std::remove_pointer_t<U>>) w << "<function>";
        else w.stream(const_cast<const void*>(static_cast<const volatile void*>(x)));
    } else if constexpr (RenderMint<U>::value) {
        w.color(33);
        w << +x.val();
        w.reset();
    } else if constexpr (render_range::Iterable<U>::value) render_range::print(w, x, depth);
    else render_extra(w, x, depth);
}


// マクロで文字列化した式を呼び出し箇所ごとに一度だけ分割する。
// テンプレート引数の '<' は比較演算子と区別できないため、個数が合わなければ一括表示。
struct Names {
    SV raw;
    std::vector<SV> parts;
    explicit Names(SV s) : raw(s) {
        std::size_t start = 0, level = 0;
        auto add = [&](std::size_t end) {
            auto part = s.substr(start, end - start);
            while (!part.empty() && part.front() == ' ') part.remove_prefix(1);
            while (!part.empty() && part.back() == ' ') part.remove_suffix(1);
            parts.push_back(part);
            start = end + 1;
        };
        for (std::size_t i = 0; i < s.size(); ++i) {
            const char c = s[i];
            if (c == '"' && i && s[i - 1] == 'R') {
                auto l = s.find('(', i + 1);
                if (l == SV::npos || l - i > 17) { parts.clear(); return; }
                std::string end = ")" + std::string(s.substr(i + 1, l - i - 1)) + "\"";
                auto r = s.find(end, l + 1);
                if (r == SV::npos) { parts.clear(); return; }
                i = r + end.size() - 1;
            } else if (c == '\'' && i && s[i - 1] >= '0' && s[i - 1] <= '9') {
                continue; // 1'000
            } else if (c == '\'' || c == '"') {
                for (++i; i < s.size() && s[i] != c; ++i)
                    if (s[i] == '\\') ++i;
                if (i >= s.size()) { parts.clear(); return; }
            } else if (c == '(' || c == '[' || c == '{') ++level;
            else if (c == ')' || c == ']' || c == '}') {
                if (!level) { parts.clear(); return; }
                --level;
            } else if (c == ',' && !level) add(i);
        }
        if (level) parts.clear();
        else if (!s.empty()) add(s.size());
    }
};

struct Location { const char* file; int line; const char* function; };
inline thread_local std::size_t indent = 0;
inline void prefix(Writer& w, Location at, bool force = false) {
    const auto& opt = options();
    if (opt.show_line || opt.show_file || opt.show_function || force) {
        w.color(90);
        w << '[';
        if (opt.show_file || force) {
            SV file(at.file);
            w << file.substr(file.find_last_of("/\\") + 1);
            if (opt.show_line || force) w << ':';
        }
        if (opt.show_line || force) w << 'L' << at.line;
        if (opt.show_function) {
            if (opt.show_line || opt.show_file || force) w << ' ';
            w << at.function;
        }
        w << "] ";
        w.reset();
    }
    for (std::size_t i = 0; i < indent && !w.full(); ++i) w << "  ";
}
inline void label(Writer& w, SV name) {
    w.color(36);
    w.plain(name.data(), name.size());
    w.reset();
    w.plain(" = ", 3);
}
template<class... Ts>
auto refs(const Ts&... xs) { return std::tie(xs...); }

template<class Tuple>
void fields(Writer& w, const Names& names, const Tuple& values, std::size_t depth = 0, SV sep = " | ") {
    const bool named = names.parts.size() == std::tuple_size<Tuple>::value;
    if (!named && !names.raw.empty()) label(w, names.raw);
    std::size_t i = 0;
    auto field = [&](const auto& x) {
        if (w.full()) return;
        const auto pos = w.data.size(), col = w.column;
        const auto delimiter = named ? sep : SV(", ");
        if (i) w << delimiter;
        if (named) label(w, names.parts[i]);
        render(w, x, depth);
        if (i && !w.full() && options().width && w.column > options().width &&
            w.column >= col + delimiter.size() && w.data.find('\n', pos) == std::string::npos) {
            w.data.replace(pos, delimiter.size(), "\n  ");
            w.column = 2 + w.column - col - delimiter.size();
        }
        ++i;
    };
    std::apply([&](const auto&... xs) { (field(xs), ...); }, values);
}

// 整数 1 個なら行番号も含めてスタック上で整形し、出力は 1 回にまとめる。
template<class I>
bool log_integer(Location at, const Names& names, const I& value) {
    if constexpr (std::is_integral_v<I> && !std::is_volatile_v<I> &&
                  !std::is_same_v<I, char> && !std::is_same_v<I, bool>) {
        if constexpr (sizeof(I) <= 8) {
            const auto& opt = options();
            if (opt.color || opt.show_file || opt.show_function || !opt.max_depth ||
                indent || names.parts.size() != 1) return false;
            const auto name = names.parts.front();
            if (name.size() > 80) return false;
            const auto x = +value;
            if (opt.symbolic && infinity_name(x)) return false;
            char buf[128];
            auto p = buf;
            if (opt.show_line) {
                *p++ = '['; *p++ = 'L';
                p = std::to_chars(p, p + 11, at.line).ptr;
                *p++ = ']'; *p++ = ' ';
            }
            p += name.copy(p, name.size());
            *p++ = ' '; *p++ = '='; *p++ = ' ';
            p = std::to_chars(p, p + 20, x).ptr;
            if (static_cast<std::size_t>(p - buf) > opt.max_chars) return false;
            *p++ = '\n';
            if (debug_out) debug_out->write(buf, p - buf);
            return true;
        }
    }
    return false;
}

template<class Tuple>
void log(Location at, const Names& names, const Tuple& values) {
    if constexpr (std::tuple_size_v<Tuple> == 1) {
        if (log_integer(at, names, std::get<0>(values))) return;
    }
    Writer w;
    prefix(w, at);
    fields(w, names, values);
    w.flush();
}

struct Scope {
    template<class Tuple> Scope(Location at, const Names& names, const Tuple& values) {
        Writer w;
        prefix(w, at);
        w << at.function << '(';
        fields(w, names, values, 0, ", ");
        w << ')';
        w.flush();
        ++indent;
    }
    Scope(const Scope&) = delete;
    ~Scope() { --indent; }
};

using Clock = std::chrono::steady_clock;
inline void elapsed(Location at, SV name, Clock::duration span) {
    Writer w;
    prefix(w, at);
    w << name << ": ";
    w.stream(std::chrono::duration<double, std::milli>(span).count());
    w << " ms";
    w.flush();
}
struct Timer {
    Location at;
    std::string name;
    Clock::time_point start = Clock::now();
    Timer(Location loc, SV title) : at(loc), name(title) {}
    Timer(const Timer&) = delete;
    ~Timer() { elapsed(at, name, Clock::now() - start); }
};
inline void lap(Location at, SV name) {
    static thread_local auto last = Clock::now();
    auto now = Clock::now();
    auto delta = now - last;
    last = now;
    elapsed(at, name.empty() ? "elapsed" : name, delta);
}

template<class T>
bool sample(T n, bool every, std::uint64_t& counter) {
    if (n <= 0) return false;
    auto k = static_cast<std::uint64_t>(n);
    if (every) return k && ++counter % k == 0;
    if (counter >= k) return false;
    ++counter;
    return true;
}


// 添字を保持して、長さの違いも含めて走査する。first モードは最初の差で終了する。
struct Diff {
    Writer& w;
    bool first;
    std::size_t count = 0;
    std::vector<std::size_t> path;

    bool next() {
        if (++count > options().max_elements || w.full()) return false;
        w << "\n  ";
        for (auto index : path) w << '[' << index << ']';
        if (!path.empty()) w << ' ';
        return true;
    }
    // 文字列リテラルの終端は値に含めない。終端のない生配列も範囲内だけを読む。
    template<class T> static constexpr bool char_array =
        std::is_array_v<T> && std::is_same_v<std::remove_extent_t<T>, char>;
    template<std::size_t N> static SV text(const char (&s)[N]) {
        return SV(s, std::find(s, s + N, '\0') - s);
    }
    template<class T> static constexpr bool integer =
        std::is_integral_v<T> || std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>;
    template<class A, class B>
    static bool equal(const A& a, const B& b) {
        // strict C++17 では __int128_t に標準の整数用 type_traits を使えない処理系がある。
        constexpr bool sa = std::is_signed_v<A> || std::is_same_v<A, __int128_t>;
        constexpr bool sb = std::is_signed_v<B> || std::is_same_v<B, __int128_t>;
        if constexpr (integer<A> && integer<B> && sa != sb) {
            if constexpr (sa) return a >= 0 && magnitude_of(a) == magnitude_of(b);
            else return b >= 0 && magnitude_of(a) == magnitude_of(b);
        } else return a == b;
    }
    template<class A, class B>
    void visit(const A& a, const B& b) {
        if constexpr (char_array<A>) visit(text(a), b);
        else if constexpr (char_array<B>) visit(a, text(b));
        else if constexpr (render_range::Iterable<A>::value && render_range::Iterable<B>::value &&
                      !render_range::Associative<A>::value && !render_range::Associative<B>::value) {
            using std::begin;
            using std::end;
            auto i = begin(a);
            auto j = begin(b);
            auto left = end(a);
            auto right = end(b);
            path.push_back(0);
            while (i != left && j != right) {
                visit(*i, *j);
                if (first && count) break;
                ++i;
                ++j;
                ++path.back();
            }
            if (!(first && count) && (i != left || j != right) && next()) {
                w << "length mismatch: ";
                if constexpr (render_range::Sized<A>::value && render_range::Sized<B>::value)
                    w << std::size(a) << " != " << std::size(b);
                else w << (i == left ? "left ended" : "right ended");
            }
            path.pop_back();
        } else if (!equal(a, b) && next()) {
            render(w, a);
            w << " != ";
            render(w, b);
        }
    }
    void summary() {
        if (first && count) return;
        if (count > options().max_elements) w << "\n  ...";
        w << '\n' << count << (count == 1 ? " difference" : " differences");
    }
};

template<class A, class B>
void compare(Location at, SV lhs, SV rhs, const A& a, const B& b, bool first) {
    Writer w;
    prefix(w, at);
    w << lhs << " vs " << rhs;
    Diff diff{w, first, 0, {}};
    diff.visit(a, b);
    if (!diff.count) return;
    diff.summary();
    w.flush();
}

[[noreturn]] inline void stop(Writer& w) {
    w.flush();
    if (debug_out) debug_out->flush();
    std::abort();
}
template<class Context>
[[noreturn]] void fail(Location at, SV condition, Context context) {
    Writer w;
    prefix(w, at, true);
    w.color(31);
    w << "Assertion failed: " << condition;
    w.reset();
    context(w);
    stop(w);
}
template<class A, class B, class Context>
void assert_equal(Location at, SV lhs, SV rhs, const A& a, const B& b, Context context) {
    Writer w;
    Diff diff{w, true, 0, {}};
    diff.visit(a, b);
    if (!diff.count) return;
    Writer failure;
    prefix(failure, at, true);
    failure.color(31);
    failure << "Assertion failed: " << lhs << " == " << rhs;
    failure.reset();
    failure << w.data;
    context(failure);
    stop(failure);
}

template<class... Ts>
void message(Writer& w, const Ts&... args) {
    auto emit = [&](const auto& x) {
        using T = std::decay_t<decltype(x)>;
        if constexpr (std::is_same_v<T, const char*> || std::is_same_v<T, char*>) {
            if constexpr (std::is_array_v<std::remove_reference_t<decltype(x)>>) {
                std::size_t i = 0;
                while (i < std::size(x) && x[i] && i < w.remaining()) ++i;
                w << SV(x, i);
            } else if (x) w << SV(x);
            else w << "nullptr";
        } else if constexpr (std::is_convertible_v<decltype(x), SV>) w << SV(x);
        else render(w, x);
    };
    (emit(args), ...);
}
} // namespace detail

// 既存の低水準 API は行番号・末尾の改行なし。
template<class... Ts>
void debug_print(const Ts&... xs) {
    detail::Writer w;
    [[maybe_unused]] std::size_t n = 0;
    ((w << (n++ ? ", " : ""), detail::render(w, xs)), ...);
    w.flush(false);
}
template<class Tuple, std::size_t... Is>
void print_tuple(const Tuple& t, std::index_sequence<Is...>) {
    debug_print(std::get<Is>(t)...);
}
} // namespace debug

inline void Initialize_DebugOutput() { debug::set_file("debug.txt"); }


#define MKREEM_DBG_AT ::debug::detail::Location{__FILE__, __LINE__, __func__}
#define MKREEM_DBG_NAMES(text) []() -> const ::debug::detail::Names& { \
    static const ::debug::detail::Names names(text); return names; \
}()
#define MKREEM_DBG_CAT_(x, y) x##y
#define MKREEM_DBG_CAT(x, y) MKREEM_DBG_CAT_(x, y)
#define MKREEM_DBG_LOG(text, ...) \
    ::debug::detail::log(MKREEM_DBG_AT, MKREEM_DBG_NAMES(text), ::debug::detail::refs(__VA_ARGS__))
#define debug(...) do { MKREEM_DBG_LOG(#__VA_ARGS__, __VA_ARGS__); } while (false)
#define debug_if(cond, ...) do { \
    if (cond) MKREEM_DBG_LOG(#__VA_ARGS__, __VA_ARGS__); \
} while (false)
#define MKREEM_DBG_COUNT(k, every, text, ...) do { \
    static thread_local std::uint64_t mkreem_dbg_count = 0; \
    if (::debug::detail::sample((k), every, mkreem_dbg_count)) MKREEM_DBG_LOG(text, __VA_ARGS__); \
} while (false)
#define debug_once(...) MKREEM_DBG_COUNT(1, false, #__VA_ARGS__, __VA_ARGS__)
#define debug_first(k, ...) MKREEM_DBG_COUNT(k, false, #__VA_ARGS__, __VA_ARGS__)
#define debug_every(k, ...) MKREEM_DBG_COUNT(k, true, #__VA_ARGS__, __VA_ARGS__)
#define debug_scope(...) ::debug::detail::Scope MKREEM_DBG_CAT(mkreem_dbg_scope_, __COUNTER__)( \
    MKREEM_DBG_AT, MKREEM_DBG_NAMES(#__VA_ARGS__), ::debug::detail::refs(__VA_ARGS__))
#define DEBUG_FIELDS(...) \
    void mkreem_debug_fields(::debug::detail::Writer& mkreem_dbg_writer, std::size_t mkreem_dbg_depth) const { \
        mkreem_dbg_writer << '{'; \
        ::debug::detail::fields(mkreem_dbg_writer, MKREEM_DBG_NAMES(#__VA_ARGS__), \
            ::debug::detail::refs(__VA_ARGS__), mkreem_dbg_depth + 1, ", "); \
        mkreem_dbg_writer << '}'; \
    }

#define MKREEM_DBG_VIEW(fn, text, ...) do { \
    ::debug::detail::Writer mkreem_dbg_writer; \
    ::debug::detail::prefix(mkreem_dbg_writer, MKREEM_DBG_AT); \
    ::debug::detail::label(mkreem_dbg_writer, text); \
    ::debug::detail::view_##fn(mkreem_dbg_writer, __VA_ARGS__); \
    mkreem_dbg_writer.flush(); \
} while (false)
#define debug_grid(...) MKREEM_DBG_VIEW(grid, #__VA_ARGS__, __VA_ARGS__)
#define debug_slice(...) MKREEM_DBG_VIEW(slice, #__VA_ARGS__, __VA_ARGS__)
#define debug_index(...) MKREEM_DBG_VIEW(index, #__VA_ARGS__, __VA_ARGS__)
#define debug_graph(...) MKREEM_DBG_VIEW(graph, #__VA_ARGS__, __VA_ARGS__)
#define debug_groups(...) MKREEM_DBG_VIEW(groups, #__VA_ARGS__, __VA_ARGS__)
#define debug_bits(...) MKREEM_DBG_VIEW(bits, #__VA_ARGS__, __VA_ARGS__)
#define debug_tree(...) MKREEM_DBG_VIEW(tree, #__VA_ARGS__, __VA_ARGS__)
#define debug_msg(...) do { \
    ::debug::detail::Writer mkreem_dbg_writer; \
    ::debug::detail::prefix(mkreem_dbg_writer, MKREEM_DBG_AT); \
    ::debug::detail::message(mkreem_dbg_writer, __VA_ARGS__); \
    mkreem_dbg_writer.flush(); \
} while (false)
#define debug_line() debug_msg("----------------------------------------")
#define debug_time(...) ::debug::detail::lap(MKREEM_DBG_AT, {__VA_ARGS__})
#define debug_timer(name) ::debug::detail::Timer MKREEM_DBG_CAT(mkreem_dbg_timer_, __COUNTER__)( \
    MKREEM_DBG_AT, (name))

#define debug_diff(a, b) ::debug::detail::compare(MKREEM_DBG_AT, #a, #b, (a), (b), false)
#define debug_diff_first(a, b) ::debug::detail::compare(MKREEM_DBG_AT, #a, #b, (a), (b), true)
#define MKREEM_DBG_CONTEXT(text, ...) [&](::debug::detail::Writer& mkreem_dbg_writer) { \
    if constexpr (sizeof(text) > 1) { \
        mkreem_dbg_writer << '\n'; \
        ::debug::detail::fields(mkreem_dbg_writer, MKREEM_DBG_NAMES(text), ::debug::detail::refs(__VA_ARGS__)); \
    } \
}
#define debug_assert(cond, ...) do { \
    if (!(cond)) ::debug::detail::fail(MKREEM_DBG_AT, #cond, MKREEM_DBG_CONTEXT(#__VA_ARGS__, __VA_ARGS__)); \
} while (false)
#define debug_assert_eq(a, b, ...) ::debug::detail::assert_equal(MKREEM_DBG_AT, #a, #b, (a), (b), \
    MKREEM_DBG_CONTEXT(#__VA_ARGS__, __VA_ARGS__))

#endif // LOCAL
#endif // Debug_HPP
