#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace embr::dsp { namespace detail { inline namespace v1 {

// c++17 twin of concepts::FixedIndexable, not used yet
template <class V, class = void>
struct is_fixed_indexable : std::false_type {};

template <class V>
struct is_fixed_indexable<V, std::void_t<
    decltype(std::declval<V&>()[size_t{}]),
    std::integral_constant<size_t, std::remove_cv_t<V>::size()>>> : std::true_type {};

template <class V>
constexpr bool is_fixed_indexable_v = is_fixed_indexable<std::remove_reference_t<V>>::value;

}}

// Matrix tag plumbing.  Each matrix-like type may name a 'tag' type (e.g.
// math::vector_tag) that decides which other matrix-like types it mixes with in
// element wise ops and comparisons.  dsp::matrix is untagged (void), the low
// level type that mixes with everyone.  Consumed by detail::ops and operators.h
namespace internal {

/// std::remove_cvref_t, which is c++20 only
template <class T>
using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

/// The tag a matrix-like T names via 'T::tag'.  Types without one, such as
/// scalars or plain indexables, yield void and count as untagged
template <class T, class = void>
struct tag_of { using type = void; };

template <class T>
struct tag_of<T, std::void_t<typename T::tag>> { using type = typename T::tag; };

/// tag_of for T with cv and reference stripped
template <class T>
using tag_of_t = typename tag_of<remove_cvref_t<T>>::type;

/// Two tags may mix when they're the same, or when either is void.  Symmetric,
/// so 'a op b' and 'b op a' agree.  c++17 twin of concepts::CompatibleTag
template <class LhsTag, class RhsTag>
constexpr bool is_compatible_tag_v =
    std::is_same_v<LhsTag, RhsTag> || std::is_void_v<LhsTag> || std::is_void_v<RhsTag>;

}

}

namespace embr::dsp::detail { inline namespace v1 {

template <class Matrix>
struct matrix_traits
{
    using tag = internal::tag_of_t<Matrix>;
    using indexed_type = decltype(std::declval<Matrix>()[size_t{}]);
    using value_type = std::remove_reference_t<indexed_type>;
    //using value_type = typename Matrix::value_type;
    using reference = value_type&;
    using const_reference = const value_type&;

    // 23DEC26 MB - Future site of 'clamp' overrides, etc by casting to a different
    // matrix with those traits
    template <class T>
    EMBR_DSP_INLINE static constexpr const T& rvalue_postprocess(const T& v)
    {
        return v;
    }
};


}}

