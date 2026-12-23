#ifndef Debug_HPP
#define Debug_HPP

// 提出時はデバッグ式を構文解析・評価せず、出力用の大域オブジェクトも持たない。
#ifndef LOCAL
namespace debug {
template<class T> inline bool set_file(const T&) { return false; }
template<class T> inline void set_output(T&) {}
inline void set_show_line(bool) {}
inline void set_precision(int) {}
inline void set_symbolic(bool) {}
inline void set_max_elements(decltype(sizeof(0))) {}
inline void set_max_chars(decltype(sizeof(0))) {}
inline void set_max_depth(decltype(sizeof(0))) {}
} // namespace debug
inline void Initialize_DebugOutput() {}
#define debug(...) do {} while (false)
#define debug_if(...) debug()
#define debug_first(...) debug()
#define debug_grid(...) debug()
#define debug_slice(...) debug()
#define debug_bits(...) debug()
#define debug_diff(...) debug()
#define debug_diff_first(...) debug()
#define debug_assert(...) debug()
#define debug_assert_eq(...) debug()
#define DEBUG_FIELDS(...)
#else

// macros.hpp の all(x) が std::bitset::all() を置換しないようにする。
#pragma push_macro("all")
#undef all
#include <algorithm>
#include <array>
#include <bitset>
#include <charconv>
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
#include <utility>
#include <variant>
#include <vector>
#pragma pop_macro("all")

inline std::ofstream debug_outfile;
inline std::ostream* debug_out = &std::cout;

namespace debug {
namespace detail {
inline bool show_line = true, symbolic = true;
inline int precision = 12;
inline std::size_t max_elements = 64, max_chars = 16384, max_depth = 12;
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
inline void set_show_line(bool b) { detail::show_line = b; }
inline void set_precision(int n) { detail::precision = std::clamp(n, 1, 100); }
inline void set_symbolic(bool b) { detail::symbolic = b; }
inline void set_max_elements(std::size_t n) { detail::max_elements = n; }
inline void set_max_chars(std::size_t n) { detail::max_chars = n; }
inline void set_max_depth(std::size_t n) { detail::max_depth = n; }

namespace detail {
using SV = std::string_view;

// 通常のログは固定バッファに収め、長いときだけ拡張する。
struct Writer {
    char buf[768];
    std::string extra;
    std::size_t used = 0;
    bool clipped = false;

    std::size_t remaining() const { return used < max_chars ? max_chars - used : 0; }
    bool can_write() {
        if (remaining()) return true;
        clipped = true;
        return false;
    }
    Writer& operator<<(SV s) {
        if (s.size() > remaining()) {
            s = s.substr(0, remaining());
            clipped = true;
        }
        if (s.empty()) return *this;
        if (used + s.size() <= sizeof(buf)) s.copy(buf + used, s.size());
        else {
            if (extra.empty()) extra.assign(buf, used);
            extra.append(s);
        }
        used += s.size();
        return *this;
    }
    Writer& operator<<(char c) {
        if (used < sizeof(buf) && remaining()) buf[used++] = c;
        else *this << SV(&c, 1);
        return *this;
    }
    template<class T, std::enable_if_t<std::is_integral_v<T> && (sizeof(T) <= 8), int> = 0>
    Writer& operator<<(T n) {
        if (used + 20 <= sizeof(buf) && remaining() >= 20) {
            used = std::to_chars(buf + used, buf + used + 20, +n).ptr - buf;
        } else {
            char tmp[20];
            *this << SV(tmp, std::to_chars(tmp, tmp + 20, +n).ptr - tmp);
        }
        return *this;
    }
    template<class T> void stream(const T& x) {
        struct Buffer : std::streambuf {
            Writer& w;
            explicit Buffer(Writer& dst) : w(dst) {}
            int_type overflow(int_type c) override {
                if (!traits_type::eq_int_type(c, traits_type::eof())) w << traits_type::to_char_type(c);
                return w.clipped ? traits_type::eof() : traits_type::not_eof(c);
            }
            std::streamsize xsputn(const char* p, std::streamsize n) override {
                w << SV(p, n);
                return n;
            }
        } buffer(*this);
        std::ostream os(&buffer);
        os.precision(precision);
        os << x;
    }
    SV text(bool newline = false) {
        if (clipped) {
            auto p = extra.empty() ? buf : extra.data();
            std::fill(p + used - std::min<std::size_t>(3, used), p + used, '.');
        }
        if (newline) {
            if (used == sizeof(buf)) extra.assign(buf, used);
            if (extra.empty()) buf[used] = '\n';
            else extra.push_back('\n');
        }
        return {extra.empty() ? buf : extra.data(), used + newline};
    }
    void flush(bool newline = true) {
        auto s = text(newline);
        if (debug_out) debug_out->write(s.data(), s.size());
    }
};

template<class T> void render(Writer&, const T&, std::size_t depth = 0);
template<class T> constexpr bool integer =
    std::is_integral_v<T> || std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>;
template<class T> constexpr bool is_signed_int = std::is_signed_v<T> || std::is_same_v<T, __int128_t>;

inline void render_quoted(Writer& w, const char* data, std::size_t n,
                          char quote, bool c_string = false) {
    w << quote;
    for (std::size_t i = 0; i < n && w.can_write(); ++i) {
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
}

// 符号なし型で絶対値を取り、最小値と 128 bit にも対応する。
template<class T>
auto magnitude(T x) {
    using U = std::conditional_t<(sizeof(T) > 8), __uint128_t, unsigned long long>;
    U n = static_cast<U>(x);
    if constexpr (is_signed_int<T>) if (x < 0) return U(0) - n;
    return n;
}
template<class T>
void number(Writer& w, T x, bool symbols = symbolic) {
    auto n = magnitude(x);
    if (symbols && (n == 1000390039ULL || n == 1000000039000000039ULL)) {
        if constexpr (is_signed_int<T>) if (x < 0) w << '-';
        w << (n == 1000390039ULL ? "INF" : "LLINF");
    } else if constexpr (sizeof(T) <= 8) w << +x;
    else {
        char digits[40];
        auto last = digits + sizeof(digits), p = last;
        do {
            *--p = static_cast<char>('0' + n % 10);
            n /= 10;
        } while (n);
        if constexpr (is_signed_int<T>) if (x < 0) *--p = '-';
        w << SV(p, last - p);
    }
}

using std::begin;
using std::end;
template<class T, template<class> class Probe, class = void>
inline constexpr bool has = false;
template<class T, template<class> class Probe>
inline constexpr bool has<T, Probe, std::void_t<Probe<T>>> = true;

template<class T> using Ref = const T&;
template<class T> using Fields = decltype(std::declval<Ref<T>>().mkreem_debug_fields(std::declval<Writer&>(), 0));
template<class T> using Mint = std::enable_if_t<integer<
    std::decay_t<decltype(std::declval<Ref<T>>().val())>>, decltype(T::mod())>;
template<class T> using Printable = decltype(std::declval<std::ostream&>() << std::declval<Ref<T>>());
template<class T> using Iterable = decltype(begin(std::declval<Ref<T>>()), end(std::declval<Ref<T>>()));
template<class T> using Sized = decltype(std::size(std::declval<Ref<T>>()));
template<class T> using Key = typename T::key_type;
template<class T> using Mapped = typename T::mapped_type;
template<class T> using Reversible = std::enable_if_t<std::is_base_of_v<std::bidirectional_iterator_tag,
    typename std::iterator_traits<T>::iterator_category>>;

// 要素数が既知の双方向列は、先頭と末尾だけをたどる。
template<class T>
void range(Writer& w, const T& x, std::size_t depth) {
    auto it = begin(x);
    auto last = end(x);
    constexpr bool both = has<T, Sized> && has<decltype(it), Reversible> &&
                          std::is_same_v<decltype(it), decltype(last)>;
    auto item = [&](const auto& v) {
        if constexpr (has<T, Mapped>) {
            render(w, v.first, depth + 1);
            w << ": ";
            render(w, v.second, depth + 1);
        } else render(w, v, depth + 1);
    };
    std::size_t head = max_elements;
    if constexpr (both) if (std::size(x) > max_elements) head -= max_elements / 2;
    w << (has<T, Key> ? '{' : '[');
    for (std::size_t i = 0; i < head && it != last && w.can_write(); ++i, ++it) {
        if (i) w << ',' << ' ';
        item(*it);
    }
    bool more = it != last && w.can_write();
    if (more) {
        w << (head ? ", ..." : "...");
        if constexpr (both) {
            auto tail = last;
            for (std::size_t k = 0; k < max_elements / 2; ++k) --tail;
            for (; tail != last && w.can_write(); ++tail) {
                w << ',' << ' ';
                item(*tail);
            }
        }
    }
    w << (has<T, Key> ? '}' : ']');
    if constexpr (has<T, Sized>) if (more) w << " (size=" << std::size(x) << ')';
}

template<class T, class C>
void extra(Writer& w, const std::queue<T, C>& q, std::size_t d) {
    w << "queue(size=" << q.size();
    if (!q.empty()) {
        w << ", front=";
        render(w, q.front(), d + 1);
        w << ", back=";
        render(w, q.back(), d + 1);
    }
    w << ')';
}
template<class Q>
void top(Writer& w, SV name, const Q& q, std::size_t d) {
    w << name << "(size=" << q.size();
    if (!q.empty()) {
        w << ", top=";
        render(w, q.top(), d + 1);
    }
    w << ')';
}
template<class T, class C>
void extra(Writer& w, const std::stack<T, C>& q, std::size_t d) { top(w, "stack", q, d); }
template<class T, class C, class F>
void extra(Writer& w, const std::priority_queue<T, C, F>& q, std::size_t d) { top(w, "priority_queue", q, d); }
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
void extra(Writer& w, const std::tuple<Ts...>& x, std::size_t depth) {
    render_tuple(w, x, depth);
}
template<class T, class U>
void extra(Writer& w, const std::pair<T, U>& x, std::size_t depth) {
    render_tuple(w, x, depth);
}
template<class T>
void extra(Writer& w, const std::optional<T>& x, std::size_t depth) {
    if (!x) w << "nullopt";
    else {
        w << "optional(";
        render(w, *x, depth + 1);
        w << ')';
    }
}
template<class... Ts>
void extra(Writer& w, const std::variant<Ts...>& x, std::size_t depth) {
    if (x.valueless_by_exception()) w << "valueless_by_exception";
    else {
        w << "variant<" << x.index() << ">(";
        std::visit([&](const auto& v) { render(w, v, depth + 1); }, x);
        w << ')';
    }
}
template<std::size_t N>
void extra(Writer& w, const std::bitset<N>& x, std::size_t) {
    for (std::size_t i = N; i && w.can_write(); --i) w << (x[i - 1] ? '1' : '0');
}
template<class T>
void extra(Writer& w, const std::reference_wrapper<T>& x, std::size_t depth) {
    render(w, x.get(), depth + 1);
}
template<class T>
void extra(Writer& w, const T& x, std::size_t) {
    if constexpr (has<T, Printable>) w.stream(x);
    else if constexpr (std::is_enum_v<T>) number(w, static_cast<std::underlying_type_t<T>>(x));
    else w << "<unprintable>";
}

template<class T>
void render(Writer& w, const T& x, std::size_t depth) {
    if (!w.can_write()) return;
    if (depth >= max_depth) {
        w << "...";
        return;
    }
    using U = std::remove_cv_t<T>;
    if constexpr (has<U, Fields>) x.mkreem_debug_fields(w, depth);
    else if constexpr (std::is_same_v<U, bool> || std::is_same_v<U, std::vector<bool>::reference>) {
        w << (x ? "true" : "false");
    } else if constexpr (std::is_same_v<U, char>) {
        const char c = x;
        render_quoted(w, &c, 1, '\'');
    } else if constexpr (integer<U>) {
        number(w, x);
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
    } else if constexpr (has<U, Mint>) {
        number(w, +x.val(), false);
    } else if constexpr (has<U, Iterable>) range(w, x, depth);
    else extra(w, x, depth);
}

template<class T>
void view_slice(Writer& w, const T& x, int l, int r) {
    auto start = std::size_t(std::max(l, 0));
    auto stop = std::min<std::size_t>(std::max(r, 0), std::size(x));
    w << '[';
    for (auto i = start; i < stop && w.can_write(); ++i) {
        if (i != start) w << ',' << ' ';
        if (i - start >= max_elements) { w << "..."; break; }
        w << i << ": ";
        render(w, x[i], 1);
    }
    w << ']';
}

template<class Test>
void bits(Writer& w, std::size_t n, Test test) {
    w << "0b";
    std::size_t count = 0;
    for (auto i = n; i && w.can_write(); --i) {
        const bool on = test(i - 1);
        count += on;
        w << (on ? '1' : '0');
    }
    w << " (popcount=" << count << ", set=[";
    std::size_t k = 0;
    for (std::size_t i = 0; i < n && k < count && w.can_write(); ++i) {
        if (!test(i)) continue;
        if (k) w << ',' << ' ';
        if (k++ >= max_elements) { w << "..."; break; }
        w << i;
    }
    w << "])";
}

template<class T>
void view_bits(Writer& w, const T& x, int n = int(sizeof(T) * 8)) {
    static_assert(integer<T>, "expected an integer");
    bits(w, std::clamp(n, 0, int(sizeof(T) * 8)), [&](std::size_t i) {
        return (static_cast<__uint128_t>(x) >> i) & 1;
    });
}

template<std::size_t N>
void view_bits(Writer& w, const std::bitset<N>& x, int n = std::numeric_limits<int>::max()) {
    bits(w, std::min<std::size_t>(N, std::max(0, n)), [&](std::size_t i) { return x[i]; });
}

template<class T> using GridLike = decltype(std::declval<Ref<T>>().height(),
    std::declval<Ref<T>>().width(), std::declval<Ref<T>>()(0, 0));
template<class T> using MatrixLike = decltype(std::declval<Ref<T>>().rows(),
    std::declval<Ref<T>>().cols(), std::declval<Ref<T>>()(0, 0));

// 表示する部分だけを文字列に変換し、列幅をそろえる。不揃いな行にも対応。
template<class T>
void view_grid(Writer& w, const T& x, int top = 0, int bottom = std::numeric_limits<int>::max(),
               int left = 0, int right = std::numeric_limits<int>::max()) {
    auto width = [&](std::size_t i) -> std::size_t {
        if constexpr (has<T, GridLike>) return x.width();
        else if constexpr (has<T, MatrixLike>) return x.cols();
        else return std::size(x[i]);
    };
    std::size_t h;
    if constexpr (has<T, GridLike>) h = x.height();
    else if constexpr (has<T, MatrixLike>) h = x.rows();
    else h = std::size(x);
    if constexpr (has<T, GridLike> || has<T, MatrixLike>) w << h << 'x' << width(0);
    w << '\n';
    const std::size_t r1 = std::max(0, top), c1 = std::max(0, left), c2 = std::max(0, right);
    const auto r2 = std::min<std::size_t>(h, std::max(0, bottom));
    if (r1 >= r2 || c1 >= c2) { w << "[]"; return; }
    auto budget = w.remaining();
    std::vector<std::vector<std::string>> rows;
    std::vector<std::size_t> widths;
    bool more_cols = false;
    for (auto i = r1; i < r2 && i - r1 < max_elements && budget; ++i) {
        auto& row = rows.emplace_back();
        --budget;
        const auto stop = std::min(c2, width(i));
        auto j = c1;
        for (; j < stop && j - c1 < max_elements && budget; ++j) {
            Writer cell;
            if constexpr (has<T, GridLike> || has<T, MatrixLike>) render(cell, x(int(i), int(j)), 1);
            else render(cell, x[i][j], 1);
            auto& s = row.emplace_back(cell.text());
            budget -= std::min(budget, s.size() + 1);
            if (widths.size() == j - c1) widths.push_back(std::to_string(j).size());
            widths[j - c1] = std::max(widths[j - c1], s.size());
        }
        more_cols |= j < stop;
    }
    if (widths.empty() && rows.size() == r2 - r1 && !more_cols) { w << "[]"; return; }
    auto put = [&](SV s, std::size_t span) {
        for (auto i = s.size(); i < span && w.can_write(); ++i) w << ' ';
        w << s;
    };
    const auto digits = std::to_string(r2 - 1).size();
    put("", digits);
    w << " |";
    for (std::size_t j = 0; j < widths.size() && w.can_write(); ++j)
        put(std::to_string(c1 + j), widths[j] + 1);
    if (more_cols) w << " ...";
    for (std::size_t i = 0; i < rows.size() && w.can_write(); ++i) {
        w << '\n';
        put(std::to_string(r1 + i), digits);
        w << " |";
        for (std::size_t j = 0; j < rows[i].size() && w.can_write(); ++j) put(rows[i][j], widths[j] + 1);
        if (c1 + rows[i].size() < std::min(c2, width(r1 + i))) w << " ...";
    }
    if (rows.size() < r2 - r1) w << "\n...";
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

struct Location { SV file; int line; };
inline void prefix(Writer& w, Location at, bool failed = false) {
    if (failed) w << '[' << at.file.substr(at.file.find_last_of("/\\") + 1) << ":L" << at.line << "] ";
    else if (show_line) w << "[L" << at.line << "] ";
}

template<class... Ts>
auto refs(const Ts&... xs) { return std::tie(xs...); }

template<class Tuple>
void fields(Writer& w, const Names& names, const Tuple& values, std::size_t depth = 0, SV sep = " | ") {
    const bool named = names.parts.size() == std::tuple_size_v<Tuple>;
    if (!named && !names.raw.empty()) w << names.raw << " = ";
    std::size_t i = 0;
    auto field = [&](const auto& x) {
        if (i) w << (named ? sep : SV(", "));
        if (named) w << names.parts[i] << " = ";
        render(w, x, depth);
        ++i;
    };
    std::apply([&](const auto&... xs) { (field(xs), ...); }, values);
}
template<class Tuple>
void log(Location at, const Names& names, const Tuple& values) {
    Writer w;
    prefix(w, at);
    fields(w, names, values);
    w.flush();
}

// 添字を保持して、長さの違いも含めて走査する。first モードは最初の差で終了する。
struct Diff {
    Writer& w;
    bool first;
    std::size_t count = 0;
    std::vector<std::size_t> path;

    bool next() {
        if (++count > max_elements || !w.can_write()) return false;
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
    template<class A, class B>
    static bool equal(const A& a, const B& b) {
        // strict C++17 では __int128_t に標準の整数用 type_traits を使えない処理系がある。
        constexpr bool sa = is_signed_int<A>, sb = is_signed_int<B>;
        if constexpr (integer<A> && integer<B> && sa != sb) {
            if constexpr (sa) return a >= 0 && magnitude(a) == magnitude(b);
            else return b >= 0 && magnitude(a) == magnitude(b);
        } else return a == b;
    }
    template<class A, class B>
    void visit(const A& a, const B& b) {
        if constexpr (char_array<A>) visit(text(a), b);
        else if constexpr (char_array<B>) visit(a, text(b));
        else if constexpr (has<A, Iterable> && has<B, Iterable> &&
                      !has<A, Key> && !has<B, Key>) {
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
                if constexpr (has<A, Sized> && has<B, Sized>)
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
        if (count > max_elements) w << "\n  ...";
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
    w << "Assertion failed: " << condition;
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
    failure << "Assertion failed: " << lhs << " == " << rhs;
    failure << w.text();
    context(failure);
    stop(failure);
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

#define MKREEM_DBG_AT ::debug::detail::Location{__FILE__, __LINE__}
#define MKREEM_DBG_NAMES(text) []() -> const ::debug::detail::Names& { \
    static const ::debug::detail::Names names(text); return names; \
}()
#define MKREEM_DBG_LOG(text, ...) \
    ::debug::detail::log(MKREEM_DBG_AT, MKREEM_DBG_NAMES(text), ::debug::detail::refs(__VA_ARGS__))
#define debug(...) do { MKREEM_DBG_LOG(#__VA_ARGS__, __VA_ARGS__); } while (false)
#define debug_if(cond, ...) do { \
    if (cond) MKREEM_DBG_LOG(#__VA_ARGS__, __VA_ARGS__); \
} while (false)
#define debug_first(k, ...) do { \
    static thread_local std::uint64_t mkreem_dbg_count = 0; \
    const auto mkreem_dbg_limit = (k); \
    if (mkreem_dbg_limit > 0 && mkreem_dbg_count < static_cast<std::uint64_t>(mkreem_dbg_limit)) { \
        ++mkreem_dbg_count; \
        MKREEM_DBG_LOG(#__VA_ARGS__, __VA_ARGS__); \
    } \
} while (false)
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
    mkreem_dbg_writer << text << " = "; \
    ::debug::detail::view_##fn(mkreem_dbg_writer, __VA_ARGS__); \
    mkreem_dbg_writer.flush(); \
} while (false)
#define debug_grid(...) MKREEM_DBG_VIEW(grid, #__VA_ARGS__, __VA_ARGS__)
#define debug_slice(...) MKREEM_DBG_VIEW(slice, #__VA_ARGS__, __VA_ARGS__)
#define debug_bits(...) MKREEM_DBG_VIEW(bits, #__VA_ARGS__, __VA_ARGS__)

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
