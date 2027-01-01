#pragma once

#include <estd/limits.h>
#include <estd/type_traits.h>

namespace embr::bits::detail { inline namespace v2 {

/// Smallest unsigned type holding bits bits
template <unsigned bits>
using default_uint_t =
    estd::conditional_t<bits <= 8, uint8_t,
    estd::conditional_t<bits <= 16, uint16_t,
    estd::conditional_t<bits <= 32, uint32_t, uint64_t>>>;

template <class U>
inline constexpr unsigned bits_of = sizeof(U) * CHAR_BIT;

template <class T>
inline constexpr bool is_integer =
    estd::numeric_limits<T>::is_integer && !estd::is_same_v<T, bool>;

/// MSB-first primitives.  Bit 'bit' lives in p[bit / 8], counted from the
/// most significant bit of that byte
template <bit_order order>
struct bit_io;

}}