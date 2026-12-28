// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What tools/go2cpp needs of Go: slices that count their owners, arrays,
// deferred calls and shifts that may be as long as they like.

#pragma once

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <functional>
#include <initializer_list>
#include <map>
#include <tuple>
#include <type_traits>
#include <vector>

namespace go {

[[noreturn]] void fatal(const char* where);
void* take(size_t bytes);  // zeroed memory for a slice
void  give(void* p);

#ifdef GO_CHECK
#define GO_IN_RANGE(ok, what) ((ok) ? (void)0 : ::go::fatal(what))
#else
#define GO_IN_RANGE(ok, what) ((void)0)
#endif

// A slice of the machine's memory has no owner to count (own is null).
template <typename T>
struct Slice {
    T*   p   = nullptr;
    int  n   = 0;
    int  cap = 0;
    int* own = nullptr;

    Slice() = default;
    Slice(std::nullptr_t) {}
    Slice(T* at, int length) : p(at), n(length), cap(length) {}
    Slice(const Slice& o) : p(o.p), n(o.n), cap(o.cap), own(o.own) {
        if (own) ++*own;
    }
    Slice(Slice&& o) noexcept : p(o.p), n(o.n), cap(o.cap), own(o.own) { o.own = nullptr; }
    Slice& operator=(Slice o) noexcept {
        std::swap(p, o.p);
        std::swap(n, o.n);
        std::swap(cap, o.cap);
        std::swap(own, o.own);
        return *this;
    }
    ~Slice() {
        if (own && --*own == 0) give(own);
    }

    template <typename I>
    T& operator[](I i) const {
        GO_IN_RANGE((uint64_t)i < (uint64_t)n, "index");
        return p[i];
    }
    Slice sub(int64_t from, int64_t to) const {
        GO_IN_RANGE(from >= 0 && from <= to && to <= cap, "slice");
        Slice s = *this;
        s.p += from;
        s.n   = (int)(to - from);
        s.cap = (int)(cap - from);
        return s;
    }
    Slice from(int64_t at) const { return sub(at, n); }
    T*    begin() const { return p; }
    T*    end() const { return p + n; }
};

template <typename T, int N>
struct Array {
    T v[N];
    template <typename I>
    T& operator[](I i) {
        GO_IN_RANGE((uint64_t)i < (uint64_t)N, "index");
        return v[i];
    }
    template <typename I>
    const T& operator[](I i) const {
        GO_IN_RANGE((uint64_t)i < (uint64_t)N, "index");
        return v[i];
    }
    const T* begin() const { return v; }
    const T* end() const { return v + N; }
};

template <typename T> int len(const Slice<T>& s) { return s.n; }
template <typename T, int N> int len(const Array<T, N>&) { return N; }
template <typename T, int N> Slice<T> all(Array<T, N>& a) { return Slice<T>(a.v, N); }
template <typename T, int N> Slice<T> all(const Array<T, N>& a) { return Slice<T>(const_cast<T*>(a.v), N); }

// The count of owners is before the elements, which may need 8 bytes.
template <typename T>
Slice<T> make(int64_t n, int64_t cap = 0) {
    static_assert(std::is_trivially_copyable_v<T>);
    cap         = std::max(n, cap);
    auto* block = (int*)take(8 + sizeof(T) * (size_t)cap);
    *block      = 1;
    Slice<T> s((T*)((char*)block + 8), (int)cap);
    s.n   = (int)n;
    s.own = block;
    return s;
}

template <typename T>
Slice<T> append(Slice<T> s, typename std::common_type<T>::type v) {
    if (s.n == s.cap) {
        Slice<T> more = make<T>(s.n, std::max(8, 2 * s.cap));
        if (s.n) memcpy((void*)more.p, (const void*)s.p, sizeof(T) * (size_t)s.n);
        s = more;
    }
    s.p[s.n++] = v;
    return s;
}
template <typename T>
Slice<T> appendAll(Slice<T> s, const Slice<T>& more) {
    for (const T& v : more) s = append(s, v);
    return s;
}

// Lists of what holds functions
template <typename T>
std::vector<T> append(std::vector<T> s, T v) {
    s.push_back(std::move(v));
    return s;
}
template <typename T>
std::vector<T> appendAll(std::vector<T> s, const std::vector<T>& more) {
    s.insert(s.end(), more.begin(), more.end());
    return s;
}
template <typename T> int len(const std::vector<T>& s) { return (int)s.size(); }

template <typename T>
int copy(const Slice<T>& to, const Slice<T>& from) {
    const int n = std::min(to.n, from.n);
    if (n) memmove((void*)to.p, (const void*)from.p, sizeof(T) * (size_t)n);
    return n;
}
template <typename T>
void clear(const Slice<T>& s) {
    if (s.n) memset((void*)s.p, 0, sizeof(T) * (size_t)s.n);
}
template <typename T>
bool same(const Slice<T>& a, const Slice<T>& b) {
    return a.n == b.n && (a.n == 0 || memcmp(a.p, b.p, sizeof(T) * (size_t)a.n) == 0);
}
template <typename T>
Slice<T> list(std::initializer_list<T> v) {
    Slice<T> s = make<T>((int64_t)v.size());
    std::copy(v.begin(), v.end(), s.p);
    return s;
}
template <int N>
Slice<uint8_t> text(const char (&s)[N]) {
    return Slice<uint8_t>((uint8_t*)s, N - 1);
}

template <typename T> T min(T a, T b) { return b < a ? b : a; }
template <typename T> T max(T a, T b) { return a < b ? b : a; }

template <typename T, typename N>
T shl(T a, N n) {
    return (uint64_t)n >= 8 * sizeof(T) ? T(0) : T(std::make_unsigned_t<T>(a) << n);
}
template <typename T, typename N>
T shr(T a, N n) {
    if ((uint64_t)n >= 8 * sizeof(T)) return a < 0 ? T(-1) : T(0);
    return T(a >> n);
}

struct Defer {
    std::function<void()> f;
    ~Defer() { f(); }
};

// A map of pointers owns what they point to.
template <typename K, typename V>
struct Map : std::map<K, V> {
    using std::map<K, V>::map;
    Map(const Map&) = delete;
    ~Map() {
        if constexpr (std::is_pointer_v<V>) {
            for (auto& at : *this) delete at.second;
        }
    }
};

template <typename K, typename V>
std::tuple<V, bool> lookup(const std::map<K, V>& m, const K& k) {
    const auto at = m.find(k);
    return at == m.end() ? std::tuple<V, bool>{V{}, false} : std::tuple<V, bool>{at->second, true};
}

// slices.SortStableFunc and strconv.AppendUint
template <typename T, typename F>
void SortStableFunc(const Slice<T>& s, F compare) {
    std::stable_sort(s.begin(), s.end(), [&](const T& a, const T& b) { return compare(a, b) < 0; });
}
Slice<uint8_t> AppendUint(Slice<uint8_t> s, uint64_t v, int base);

inline uint16_t little16(const uint8_t* p) {
    uint16_t v;
    memcpy(&v, p, 2);
    return v;
}
inline uint32_t little32(const uint8_t* p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}
static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__);

}  // namespace go
