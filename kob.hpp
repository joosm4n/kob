#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <format>
#include <initializer_list>
#include <limits>
#include <ranges>
#include <span>
#include <sys/types.h>
#include <vector>

#define KOB_SILLY
#ifdef KOB_SILLY
    #define in :
#endif

namespace kob {

using kob_bool = unsigned char;

#define KOB_NDARRAY
#ifdef KOB_NDARRAY
template<typename T, std::size_t HEIGHT, std::size_t WIDTH = HEIGHT>
// using nd_array = std::array<std::array<T, M>, N>;
struct nd_array {
    using value_type = T;
    using size_type = std::size_t;
    using row_type = std::array<T, WIDTH>;
    using col_type = std::array<T, HEIGHT>;
    using storage_type = std::array<row_type, HEIGHT>;
    using iterator = T*;
    using const_iterator = const T*;
    using index_type = std::ptrdiff_t;

    storage_type _raw {};
    static_assert(HEIGHT > 0 && WIDTH > 0);
    static_assert(sizeof(storage_type) == HEIGHT * WIDTH * sizeof(T));

    // construction
    constexpr nd_array() = default;

    explicit constexpr nd_array(const T& fill_value) {
        fill(fill_value);
    }

    explicit constexpr nd_array(const storage_type& raw) : _raw(raw) {}

    explicit constexpr nd_array(
        std::initializer_list<std::initializer_list<T>> rows
    ) {
        // assert(rows.size() <= HEIGHT);
        std::size_t i = 0;
        for (const auto& row : rows) {
            // assert(row.size() <= WIDTH);
            std::size_t j = 0;
            for (const auto& v : row)
                _raw[i][j++] = v;
            ++i;
        }
    }

    // shape
    template<typename RT = size_type>
    static constexpr RT num_rows() noexcept {
        static_assert(
            static_cast<int64_t>(HEIGHT)
            >= static_cast<int64_t>(std::numeric_limits<RT>::min())
        );
        static_assert(
            static_cast<int64_t>(HEIGHT)
            <= static_cast<int64_t>(std::numeric_limits<RT>::max())
        );
        return static_cast<RT>(HEIGHT);
    }

    template<typename RT>
    static constexpr RT num_cols() noexcept {
        static_assert(
            static_cast<int64_t>(WIDTH)
            >= static_cast<int64_t>(std::numeric_limits<RT>::min())
        );
        static_assert(
            static_cast<int64_t>(WIDTH)
            <= static_cast<int64_t>(std::numeric_limits<RT>::max())
        );
        return static_cast<RT>(WIDTH);
    }

    static consteval size_type size() noexcept {
        return HEIGHT * WIDTH;
    }

    // row / column ranges
    constexpr row_type& row(size_type i) noexcept {
        return _raw[i];
    }

    constexpr const row_type& row(size_type i) const noexcept {
        return _raw[i];
    }

    constexpr std::span<row_type, HEIGHT> rows() noexcept {
        return _raw;
    }

    constexpr std::span<const row_type, HEIGHT> rows() const noexcept {
        return _raw;
    }

    // one column as a view (columns aren't contiguous, so this is a transform
    // view)
    constexpr auto column(size_type j) noexcept {
        static_assert(j < WIDTH);
        return _raw | std::views::transform([j](row_type& row) -> T& {
                   return row[j];
               });
    }

    constexpr auto column(size_type j) const noexcept {
        static_assert(j < WIDTH);
        return _raw
            | std::views::transform([j](const row_type& row) -> const T& {
                   return row[j];
               });
    }

    // range of column views
    constexpr auto cols() noexcept {
        return std::views::iota(size_type {0}, WIDTH)
            | std::views::transform([this](size_type j) { return column(j); });
    }

    constexpr auto cols() const noexcept {
        return std::views::iota(size_type {0}, WIDTH)
            | std::views::transform([this](size_type j) { return column(j); });
    }

    // element access
    constexpr row_type& operator[](size_type i) noexcept {
        return _raw[i];
    }

    constexpr const row_type& operator[](size_type i) const noexcept {
        return _raw[i];
    }

    constexpr T& operator()(size_type i, size_type j) noexcept {
        return _raw[i][j];
    }

    constexpr const T& operator()(size_type i, size_type j) const noexcept {
        return _raw[i][j];
    }

    constexpr T& at(size_type i, size_type j) {
        return _raw.at(i).at(j);
    }

    constexpr const T& at(size_type i, size_type j) const {
        return _raw.at(i).at(j);
    }

    constexpr T* data() noexcept {
        return _raw.front().data();
    }

    constexpr const T* data() const noexcept {
        return _raw.front().data();
    }

    // iteration (over rows)
    constexpr iterator begin() noexcept {
        return data();
    }

    constexpr iterator end() noexcept {
        return data() + size();
    }

    constexpr const_iterator begin() const noexcept {
        return data();
    }

    constexpr const_iterator end() const noexcept {
        return data() + size();
    }

    constexpr const_iterator cbegin() const noexcept {
        return begin();
    }

    constexpr const_iterator cend() const noexcept {
        return end();
    }

    constexpr auto span() noexcept {
        return std::span(data(), size());
    }

    constexpr const auto span() const noexcept {
        return std::span(data(), size());
    }

    // modifiers
    constexpr void fill(const T& value) {
        for (auto& row : _raw)
            row.fill(value);
    }

    template<typename F>
    constexpr void mut_map(F map_func) {
        for (T& v : span()) {
            v = map_func(v);
        }
    }

    template<typename F>
    constexpr nd_array map(F map_func) const {
        nd_array arr {};
        auto dest = arr.span();
        auto src = this->span();
        for (size_type i = 0; i < size(); ++i) {
            dest[i] = map_func(src[i]);
        }
        return arr;
    }

    template<typename F>
    constexpr auto filter(F filter_func) noexcept {
        return span() | std::views::filter(filter_func);
    }

    constexpr void
    swap(nd_array& other) noexcept(std::is_nothrow_swappable_v<T>) {
        _raw.swap(other._raw);
    }

    constexpr void swap_row(size_type i, row_type& other) noexcept(
        std::is_nothrow_swappable_v<T>
    ) {
        assert(i < HEIGHT);
        _raw[i].swap(other);
    }

    constexpr void swap_col(size_type j, col_type& other) noexcept(
        std::is_nothrow_swappable_v<T>
    ) {
        assert(j < WIDTH);
        for (size_type i = 0; i < HEIGHT; ++i)
            std::swap(_raw[i][j], other[i]);
    }

    // comparison
    constexpr bool operator==(const nd_array&) const = default;
    constexpr auto operator<=>(const nd_array&) const = default;

    // generic: any shape is a predicate on (row, col)
    template<typename Pred>
        requires std::predicate<Pred&, size_type, size_type>
    constexpr void fill_if(Pred pred, const T& value) {
        for (size_type i = 0; i < HEIGHT; ++i)
            for (size_type j = 0; j < WIDTH; ++j)
                if (pred(i, j))
                    _raw[i][j] = value;
    }
};

#endif

template<typename T>
constexpr T mean(std::span<const T> arr) {
    T sum = static_cast<T>(0);
    for (size_t i = 0; i < arr.size(); ++i) {
        sum += arr[i];
    }
    return sum / arr.size();
}

template<auto START, decltype(START) END, decltype(START) STEP>
consteval inline auto _range_find_size() {
    std::size_t sz = 0;
    for (auto v = START; v < END; v += STEP) {
        sz++;
    }
    return sz;
}

template<
    auto START,
    decltype(START) END,
    decltype(START) STEP = static_cast<decltype(START)>(1)>
consteval inline auto range() {
    using T = decltype(START);

    constexpr bool ascending = START < END;
    constexpr std::size_t SZ = _range_find_size<START, END, STEP>();
    T base = ascending ? START : END;

    std::array<T, SZ> out {};
    for (size_t i = 0; i < SZ; ++i) {
        out.at(i) = base;
        base = ascending ? base + STEP : base - STEP;
    }

    return out;
}

template<auto END>
consteval inline auto range() {
    using T = decltype(END);
    constexpr T STEP = static_cast<T>(1);
    constexpr std::size_t SZ = _range_find_size<static_cast<T>(0), END, STEP>();

    T base = static_cast<T>(0);
    std::array<T, SZ> out {};
    for (size_t i = 0; i < SZ; ++i) {
        out.at(i) = base;
        base += STEP;
    }
    return out;
}

template<typename T, typename Fn>
struct View {
  private:
    enum class ViewKind {
        Invalid = 0,
        Map,
        Filter,
    };

    std::span<const T> _arr;
    Fn _op;
    ViewKind _kind = ViewKind::Invalid;

    View() = default;

    View(std::span<const T> arr, Fn fn, ViewKind kind) :
        _arr(arr),
        _op(fn),
        _kind(kind) {}

  public:
    static inline auto map(std::span<const T> arr, const Fn& fn) {
        return View<T, Fn>(arr, fn, ViewKind::Map);
    }

    static inline auto filter(std::span<const T> arr, const Fn& fn) {
        return View<T, Fn>(arr, fn, ViewKind::Filter);
    }

    constexpr inline auto collect() {
        std::vector<T> out {};
        if (this->_kind == ViewKind::Invalid) {
            return out;
        }

        out.reserve(this->_arr.size());
        for (size_t i = 0; i < this->_arr.size(); ++i) {
            const auto& v = this->_arr[i];
            switch (this->_kind) {
                case ViewKind::Map:
                    out.emplace_back(this->_op(v));
                    break;
                case ViewKind::Filter:
                    if (this->_op(v))
                        out.emplace_back(v);
                    break;
                case ViewKind::Invalid:
                    return std::vector<T> {};
            }
        }
        return out;
    }
};

template<typename T, typename Fn>
constexpr inline auto map(std::span<const T> arr, const Fn& fn) {
    return View<T, Fn>::map(arr, fn);
}

template<typename T, typename Fn>
constexpr inline auto filter(std::span<const T> arr, const Fn& fn) {
    return View<T, Fn>::filter(arr, fn);
}

template<typename T, typename Fn, std::size_t N>
constexpr inline auto map(const std::array<T, N>& arr, const Fn& fn) {
    return View<T, Fn>::map(std::span {arr}, fn);
}

template<typename T, typename Fn, std::size_t N>
constexpr inline auto filter(const std::array<T, N>& arr, const Fn& fn) {
    return View<T, Fn>::filter(std::span {arr}, fn);
}

// -- ENUMERATE -- //

template<std::ranges::contiguous_range R>
    requires std::ranges::borrowed_range<R> || std::is_lvalue_reference_v<R>
constexpr auto enumerate(R&& r) {
    using Ref = std::ranges::range_reference_t<R>; // T& or const T&
    std::vector<std::pair<std::size_t, Ref>> out;
    out.reserve(std::ranges::size(r));
    std::size_t idx = 0;
    for (auto&& v : r) {
        out.emplace_back(idx++, v);
    }
    return out;
}

// -- ENUMERATE -- //

// -- DEBUG_STR -- //

template<typename T, std::size_t N = std::dynamic_extent>
constexpr inline auto
_debug_str_raw(std::span<const T, N> arr, const std::string& name = "") {
    std::string res = name + "[";
    for (const auto& v : arr) {
        res.append(std::format("{}, ", v));
    }
    res.pop_back();
    res.pop_back();
    res.push_back(']');
    return res;
}

template<typename T>
constexpr inline auto debug_str(std::span<const T> arr) {
    return _debug_str_raw(arr, "span");
}

template<typename T, std::size_t N>
constexpr inline auto debug_str(const std::array<T, N>& arr) {
    return _debug_str_raw(std::span<const T, N>(arr), "array");
}

template<typename T>
constexpr inline auto debug_str(const std::vector<T>& arr) {
    return _debug_str_raw(std::span<const T>(arr), "vector");
}

} // namespace kob

#ifdef KOB_NDARRAY
template<typename T, std::size_t N, std::size_t M>
struct std::formatter<kob::nd_array<T, N, M>> {
    std::formatter<T> elem; // the element formatter handles the spec

    constexpr auto parse(std::format_parse_context& ctx) {
        return elem.parse(ctx);
    }

    auto
    format(const kob::nd_array<T, N, M>& a, std::format_context& ctx) const {
        auto out = ctx.out();
        out = std::format_to(out, "[\n");
        for (const auto& row : a.rows()) {
            *out++ = '{';
            for (const auto& v : row) {
                ctx.advance_to(out);
                out = elem.format(v, ctx);
                *out++ = ',';
            }
            out = std::format_to(out, "}},\n");
        }
        *out++ = ']';
        return out;
    }
};
#endif
