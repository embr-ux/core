#pragma once

#include "concepts.h"

#ifndef FEATURE_EMBR_UX_SCHED_AGGRESSIVE_INLINE
#define FEATURE_EMBR_UX_SCHED_AGGRESSIVE_INLINE 1
#endif

#if defined(__GNUC__) and !defined(__clang__) and FEATURE_EMBR_UX_SCHED_AGGRESSIVE_INLINE
#define EMBR_UX_SCHED_INLINE inline __attribute__((always_inline, optimize("tree-sra,dse")))
#define EMBR_UX_SCHED_FLATTEN __attribute__((flatten, optimize("tree-sra,dse")))
#define EMBR_UX_SCHED_INLINE_FLATTEN inline __attribute__((always_inline, flatten, optimize("tree-sra,dse")))
#else
#define EMBR_UX_SCHED_INLINE
#define EMBR_UX_SCHED_FLATTEN
#define EMBR_UX_SCHED_INLINE_FLATTEN
#endif

namespace embr::ux::scheduler {

/// Base every poller inherits, supplying do-nothing consume and last_run.
/// A poller supplies
/// 'void poll_one(time_point now)', see concepts.h for the full contract
struct poller_base;

/// Polls repeatedly at a fixed period.  Pollers are templated on the Clock
/// they tell time by, which is the Clock their context runs on
template <class Clock>
class periodic;

/// Polls once each time it is scheduled
template <class Clock>
class alarm;

/// Polls on every wake, whatever the cause
template <class Clock>
class opportunistic;

/// How precisely a wake is timed
enum class granularity
{
    fine,   ///< Hardware timer alarm armed for the exact next timestamp
    coarse  ///< Unused for now.  Reserved, see divergence note in context::elected
};

template <ESTD_CPP_CONCEPT(concepts::Clock) Clock>
class context;


}
