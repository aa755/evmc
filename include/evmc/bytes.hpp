// EVMC: Ethereum Client-VM Connector API.
// Copyright 2024 The EVMC Authors.
// Licensed under the Apache License, Version 2.0.
#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <cstring>
#include <string>

namespace evmc
{
/// The char traits for byte-like types.
///
/// See: https://en.cppreference.com/w/cpp/string/char_traits.
template <typename T>
struct byte_traits : std::char_traits<char>
{
    static_assert(sizeof(T) == 1, "type must be a byte");

    using char_type = T;  ///< The byte type.

    /// Assigns c2 to c1.
    static constexpr void assign(char_type& c1, const char_type& c2) { c1 = c2; }

    /// Assigns value to each byte in [ptr, ptr+count).
    static constexpr char_type* assign(char_type* ptr, std::size_t count, char_type value)
    {
        std::fill_n(ptr, count, value);
        return ptr;
    }

    /// Returns true if bytes are equal.
    static constexpr bool eq(char_type a, char_type b) { return a == b; }

    /// Returns true if byte a is less than byte b.
    static constexpr bool lt(char_type a, char_type b) { return a < b; }

    /// Copies count bytes from src to dest. Performs correctly even if ranges overlap.
    static constexpr char_type* move(char_type* dest, const char_type* src, std::size_t count)
    {
        if (dest < src)
            std::copy_n(src, count, dest);
        else if (src < dest)
            std::copy_backward(src, src + count, dest + count);
        return dest;
    }

    /// Copies count bytes from src to dest. The ranges must not overlap.
    static constexpr char_type* copy(char_type* dest, const char_type* src, std::size_t count)
    {
        std::copy_n(src, count, dest);
        return dest;
    }

    /// Compares lexicographically the bytes in two ranges of equal length.
    static constexpr int compare(const char_type* a, const char_type* b, std::size_t count)
    {
        for (; count != 0; --count, ++a, ++b)
        {
            if (lt(*a, *b))
                return -1;
            if (lt(*b, *a))
                return 1;
        }
        return 0;
    }

    /// Returns the length of a null-terminated byte string.
    // TODO: Not constexpr
    static std::size_t length(const char_type* s)
    {
        return std::strlen(reinterpret_cast<const char*>(s));
    }

    /// Finds the value in the range of bytes and returns the pointer to the first occurrence
    /// or nullptr if not found.
    static constexpr const char_type* find(const char_type* s,
                                           std::size_t count,
                                           const char_type& value)
    {
        const auto end = s + count;
        const auto p = std::find(s, end, value);
        return p != end ? p : nullptr;
    }
};

/// String of unsigned chars representing bytes.
using bytes = std::basic_string<unsigned char, byte_traits<unsigned char>>;

/// Light-weight view over unsigned char byte sequences.
struct bytes_view
{
    using value_type = unsigned char;
    using pointer = value_type const *;
    using const_pointer = pointer;
    using reference = value_type const &;
    using const_reference = reference;
    using iterator = pointer;
    using const_iterator = iterator;
    using size_type = std::size_t;
    static constexpr size_type npos = static_cast<size_type>(-1);

    constexpr bytes_view() noexcept = default;

    constexpr bytes_view(pointer data, size_type size) noexcept
        : data_(data)
        , size_(size)
    {
    }

    constexpr bytes_view(pointer first, pointer last) noexcept
        : data_(first)
        , size_(static_cast<size_type>(last - first))
    {
    }

    template <std::size_t N>
    constexpr bytes_view(value_type const (&arr)[N]) noexcept
        : data_(arr)
        , size_(N)
    {
    }

    template <class Container,
              class = std::enable_if_t<std::is_convertible_v<
                  decltype(std::data(std::declval<Container const &>())), pointer>>>
    constexpr bytes_view(Container const &c) noexcept
        : data_(reinterpret_cast<pointer>(std::data(c)))
        , size_(static_cast<size_type>(std::size(c)))
    {
    }

    constexpr pointer data() const noexcept { return data_; }
    constexpr size_type size() const noexcept { return size_; }
    constexpr bool empty() const noexcept { return size_ == 0; }

    constexpr iterator begin() const noexcept { return data_; }
    constexpr iterator end() const noexcept { return data_ + size_; }

    constexpr reference operator[](size_type pos) const noexcept
    {
        return data_[pos];
    }

    constexpr void remove_prefix(size_type n) noexcept
    {
        if (n > size_) {
            n = size_;
        }
        data_ += n;
        size_ -= n;
    }

    constexpr void remove_suffix(size_type n) noexcept
    {
        if (n > size_) {
            n = size_;
        }
        size_ -= n;
    }

    constexpr bytes_view substr(size_type pos, size_type count = npos) const noexcept
    {
        if (pos > size_) {
            return {};
        }
        auto remaining = size_ - pos;
        if (count == npos || count > remaining) {
            count = remaining;
        }
        return {data_ + pos, count};
    }

    friend constexpr bool operator==(bytes_view lhs, bytes_view rhs) noexcept
    {
        if (lhs.size() != rhs.size()) {
            return false;
        }
        return std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    friend constexpr bool operator!=(bytes_view lhs, bytes_view rhs) noexcept
    {
        return !(lhs == rhs);
    }

    friend constexpr bool operator==(bytes_view lhs, bytes const &rhs) noexcept
    {
        return lhs == bytes_view{rhs.data(), rhs.size()};
    }

    friend constexpr bool operator==(bytes const &lhs, bytes_view rhs) noexcept
    {
        return bytes_view{lhs.data(), lhs.size()} == rhs;
    }

    friend constexpr bool operator!=(bytes_view lhs, bytes const &rhs) noexcept
    {
        return !(lhs == rhs);
    }

    friend constexpr bool operator!=(bytes const &lhs, bytes_view rhs) noexcept
    {
        return !(lhs == rhs);
    }

private:
    pointer data_{nullptr};
    size_type size_{0};
};
}  // namespace evmc
