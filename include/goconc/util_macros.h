// Utility macros used in sugar_macros.h and defer.h

#ifndef GOCONC_UTIL_MACROS_H
#define GOCONC_UTIL_MACROS_H

/// Concatenates together the prefix (e.g. gc_defer_unlock_) with a auto-incremented postfix
/// Needed to allow for multiple defers to exist in the same scope.
#define GC_CONCAT_IMPL(a, b) a##b
#define GC_CONCAT(a, b) GC_CONCAT_IMPL(a, b)
/// __COUNTER__ supports multiple defers on the same line, unlike __LINE__
#define GC_UNIQUE(prefix) GC_CONCAT(prefix, __COUNTER__)
/// Returns the number of arguments provided to the GC_GO macro, to determine which macro arity to use
#define GC_NARGS_IMPL( _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, N, ...) N
#define GC_NARGS(...) \
    GC_NARGS_IMPL(__VA_ARGS__ __VA_OPT__(,) 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1)

#endif //GOCONC_UTIL_MACROS_H
