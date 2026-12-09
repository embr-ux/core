#pragma once

// Inlining switch for embr::math, after core's scheduler and gl's.  Forces the
// small operations inline and flattens what they call, which -Og and -Os
// otherwise leave as calls.  Define FEATURE_EMBR_MATH_AGGRESSIVE_INLINE=0 to opt out

#ifndef FEATURE_EMBR_MATH_AGGRESSIVE_INLINE
#define FEATURE_EMBR_MATH_AGGRESSIVE_INLINE 1
#endif

#if defined(__GNUC__) and !defined(__clang__) and FEATURE_EMBR_MATH_AGGRESSIVE_INLINE
/// Always inline, with SRA and DSE so small vectors stay in registers
#define EMBR_MATH_INLINE inline __attribute__((always_inline, optimize("tree-sra,dse")))
/// EMBR_MATH_INLINE plus inlining everything the function calls
#define EMBR_MATH_INLINE_FLATTEN inline __attribute__((always_inline, flatten, optimize("tree-sra,dse")))
#else
#define EMBR_MATH_INLINE
#define EMBR_MATH_INLINE_FLATTEN
#endif
