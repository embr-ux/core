#pragma once

#include "fwd.h"

#include <estd/internal/macros.h>

#include <cstddef>
#if __cpp_concepts
#include <concepts>
#endif
#include <type_traits>
#include <utility>

// FixedIndexable: 'v[i]' with a std::size_t i, plus a constexpr static size()
// giving the element count.  See traits.h for the c++17 twin
// CompatibleTag: same tag or either void, see internal::is_compatible_tag_v

namespace embr::dsp {

#if __cpp_concepts

inline namespace v1 { namespace concepts {

template <class T>
concept FixedIndexable = requires(T& v)
{
    v[std::size_t{}];
    typename std::integral_constant<std::size_t, std::remove_cv_t<T>::size()>;
};

template <class LhsTag, class RhsTag>
concept CompatibleTag = std::same_as<LhsTag, RhsTag> ||
    std::is_void_v<LhsTag> || std::is_void_v<RhsTag>;

}}
#endif

}
