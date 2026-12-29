// Copyright (c) 2026 Mykhailo Balaker
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef GOCONC_SUGAR_MACROS_H
#define GOCONC_SUGAR_MACROS_H

#include <stdlib.h>

#include "scheduler.h"
#include "util_macros.h"

/// Generate a wrapper for the function to be used in @link GC_GO @endlink.
/// @details You have to call it after the function declaration if you wish to use @link GC_GO @endlink.
///
/// ```C
/// void worker(int id, const char *name) { ... }
/// GC_GO_DECLARE(worker, int, const char *)
///
/// for (int i = 0; i < 10; i++)
///    GC_GO(worker, i, "hi");
/// ```
///
/// @param fn The function to run as a goroutine (identifier, not a pointer).
/// @param ... The type(s) of every argument of the function (if there are any). Types containing commas in their
/// identifier require a typedef without those first.
/// @note Supports up to 16 arguments. Functions without arguments still need a GC_GO_DECLARE.
#define GC_GO_DECLARE(fn, ...) GC_CONCAT(GC_GO_DECLARE_, GC_NARGS(__VA_ARGS__))(fn __VA_OPT__(,) __VA_ARGS__)

//region GC_GO_DECLARE arities

#define GC_GO_DECLARE_0(fn) \
    static void fn##_gc_wrapper(void* p) { \
        (void)p; \
        fn(); \
    }
#define GC_GO_DECLARE_1(fn, T0) \
    typedef struct { T0 a0; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_2(fn, T0, T1) \
    typedef struct { T0 a0; T1 a1; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_3(fn, T0, T1, T2) \
    typedef struct { T0 a0; T1 a1; T2 a2; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_4(fn, T0, T1, T2, T3) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_5(fn, T0, T1, T2, T3, T4) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_6(fn, T0, T1, T2, T3, T4, T5) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_7(fn, T0, T1, T2, T3, T4, T5, T6) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_8(fn, T0, T1, T2, T3, T4, T5, T6, T7) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_9(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_10(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8, T9) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; T9 a9; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8, pack.a9); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_11(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; T9 a9; T10 a10; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8, pack.a9, pack.a10); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_12(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; T9 a9; T10 a10; T11 a11; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8, pack.a9, pack.a10, pack.a11); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_13(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; T9 a9; T10 a10; T11 a11; T12 a12; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8, pack.a9, pack.a10, pack.a11, pack.a12); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_14(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; T9 a9; T10 a10; T11 a11; T12 a12; T13 a13; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8, pack.a9, pack.a10, pack.a11, pack.a12, pack.a13); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_15(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; T9 a9; T10 a10; T11 a11; T12 a12; T13 a13; T14 a14; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8, pack.a9, pack.a10, pack.a11, pack.a12, pack.a13, pack.a14); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
#define GC_GO_DECLARE_16(fn, T0, T1, T2, T3, T4, T5, T6, T7, T8, T9, T10, T11, T12, T13, T14, T15) \
    typedef struct { T0 a0; T1 a1; T2 a2; T3 a3; T4 a4; T5 a5; T6 a6; T7 a7; T8 a8; T9 a9; T10 a10; T11 a11; T12 a12; T13 a13; T14 a14; T15 a15; } fn##_gc_pack; \
    static inline void fn##_gc_invoke(fn##_gc_pack pack) { \
        fn(pack.a0, pack.a1, pack.a2, pack.a3, pack.a4, pack.a5, pack.a6, pack.a7, pack.a8, pack.a9, pack.a10, pack.a11, pack.a12, pack.a13, pack.a14, pack.a15); \
    } \
    /* Used by GC_DEFER_ARGS to invoke the function without freeing the arguments struct */ \
    static inline void fn##_gc_call(void* p) { \
        fn##_gc_invoke(*(fn##_gc_pack*)p); \
    } \
    /* Used by GC_GO to invoke the function and free the arguments struct */ \
    static inline void fn##_gc_wrapper(void* p) { \
        fn##_gc_pack pack = *(fn##_gc_pack*)p; /* copy out the packed args */ \
        free(p); \
        fn##_gc_invoke(pack); \
    }
//endregion

/// Starts a new goroutine with @link GC_DEFAULT_STACK_SIZE @endlink stack size
/// Unlike the @link gc_go @endlink function, this is a macro that allows you to pass-by-value r-values and
/// loop iteration-scoped values without storing them first.
/// @param function the function that runs inside the goroutine
/// @param ... the argument(s) for said function
/// @return GC_SUCCESS on success
/// GC_GOROUTINE_ALLOC_ERROR if the goroutine could not be allocated
/// GC_STACK_ALLOC_ERROR if the stack could not be allocated
/// @note The macro copies the arguments into a struct. Structs that are passed by value have their entire
/// contents memcpy'd, which can get *very* slow for large structs. Prefer passing a pointer instead.\n
/// @note Ensure that data which you pass-by-pointer outlives the goroutine that you pass them to, or, at
/// the very least, copy the data out upon entry into the function if you can afford to do it.
#define GC_GO(function, ...) GC_CONCAT(GC_GO_, GC_NARGS(__VA_ARGS__))(function __VA_OPT__(,) __VA_ARGS__)
//region GC_GO arities
#define GC_GO_0(fn) gc_go(fn##_gc_wrapper, NULL)
#define GC_GO_1(fn, a0) gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0) }, sizeof(fn##_gc_pack))
#define GC_GO_2(fn, a0, a1) gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1) }, sizeof(fn##_gc_pack))
#define GC_GO_3(fn, a0, a1, a2) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2) }, sizeof(fn##_gc_pack))
#define GC_GO_4(fn, a0, a1, a2, a3) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3) }, sizeof(fn##_gc_pack))
#define GC_GO_5(fn, a0, a1, a2, a3, a4) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4) }, sizeof(fn##_gc_pack))
#define GC_GO_6(fn, a0, a1, a2, a3, a4, a5) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5) }, sizeof(fn##_gc_pack))
#define GC_GO_7(fn, a0, a1, a2, a3, a4, a5, a6) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6) }, sizeof(fn##_gc_pack))
#define GC_GO_8(fn, a0, a1, a2, a3, a4, a5, a6, a7) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7) }, sizeof(fn##_gc_pack))
#define GC_GO_9(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8) }, sizeof(fn##_gc_pack))
#define GC_GO_10(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8), (a9) }, sizeof(fn##_gc_pack))
#define GC_GO_11(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8), (a9), (a10) }, sizeof(fn##_gc_pack))
#define GC_GO_12(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8), (a9), (a10), (a11) }, sizeof(fn##_gc_pack))
#define GC_GO_13(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8), (a9), (a10), (a11), (a12) }, sizeof(fn##_gc_pack))
#define GC_GO_14(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8), (a9), (a10), (a11), (a12), (a13) }, sizeof(fn##_gc_pack))
#define GC_GO_15(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8), (a9), (a10), (a11), (a12), (a13), (a14) }, sizeof(fn##_gc_pack))
#define GC_GO_16(fn, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15) \
    gc_go_copy(fn##_gc_wrapper, &(fn##_gc_pack){ (a0), (a1), (a2), (a3), (a4), (a5), (a6), (a7), (a8), (a9), (a10), (a11), (a12), (a13), (a14), (a15) }, sizeof(fn##_gc_pack))
//endregion

/// Wait on multiple channel operations using a macro, without a default case.
/// @details Lets a goroutine wait on multiple communication operations.
/// Blocks until one of its cases can run, then it executes that case.
/// Checks cases in random order for fairness.
/// @warning The maximum number of cases in a select is capped at 64. Don't use the macro for the
/// block-forever empty <code>select {}</code>, instead use @link gc_select @endlink.\n
/// @warning Due to the nature of the implementation, you won't be able to check the closed flag
/// of the case. Use @link GC_SELECT_EX @endlink instead if you need it.
/// @param ... The cases (gc_select_case), one per parameter, zero-indexed.
/// @return The index of the winning case.
#define GC_SELECT(...) gc_select((gc_select_case[]){ __VA_ARGS__ }, GC_NARGS(__VA_ARGS__), false)

/// Wait on multiple channel operations using a macro, without a default case. Sets the value
/// at the given pointer to the value of the closed flag of the selected case.
/// @details Lets a goroutine wait on multiple communication operations.
/// Blocks until one of its cases can run, then it executes that case.
/// Checks cases in random order for fairness.
/// @warning The maximum number of cases in a select is capped at 64. Don't use the macro for the
/// block-forever empty <code>select {}</code>, instead use @link gc_select @endlink.\n
/// @param closed_out A boolean pointer at which to store the closed flag.
/// @param ... The cases (gc_select_case), one per parameter, zero-indexed.
/// @return The index of the winning case.
#define GC_SELECT_EX(closed_out, ...) \
    gc_select_closed((gc_select_case[]){ __VA_ARGS__ }, GC_NARGS(__VA_ARGS__), false, (closed_out))

/// Wait on multiple channel operations using a macro, with a default case.
/// @details Lets a goroutine wait on multiple communication operations.
/// Blocks until one of its cases can run, then it executes that case.
/// Checks cases in random order for fairness.
/// @warning The maximum number of cases in a select is capped at 64. Don't use the macro for a select
/// with only a default. Instead, use @link gc_select @endlink.
/// @warning Due to the nature of the implementation, you won't be able to check the closed flag
/// of the case. Use @link GC_SELECT_EX_DEFAULT @endlink instead if you need it.
/// @param ... The cases (gc_select_case), one per parameter, zero-indexed.
/// @return The index of the winning case, -1 if no case is available (default).
#define GC_SELECT_DEFAULT(...) gc_select((gc_select_case[]){ __VA_ARGS__ }, GC_NARGS(__VA_ARGS__), true)

/// Wait on multiple channel operations using a macro, with a default case. Sets the value
/// at the given pointer to the value of the closed flag of the selected case, if it isn't the default one.
/// @details Lets a goroutine wait on multiple communication operations.
/// Blocks until one of its cases can run, then it executes that case.
/// Checks cases in random order for fairness.
/// @warning The maximum number of cases in a select is capped at 64. Don't use the macro for a select
/// with only a default. Instead, use @link gc_select @endlink.
/// @param closed_out A boolean pointer at which to store the closed flag.
/// @param ... The cases (gc_select_case), one per parameter, zero-indexed.
/// @return The index of the winning case, -1 if no case is available (default).
#define GC_SELECT_EX_DEFAULT(closed_out, ...) \
    gc_select_closed((gc_select_case[]){ __VA_ARGS__ }, GC_NARGS(__VA_ARGS__), true, (closed_out))

/// Macro constructor for a select case
/// @details Creates a Receive case for a select. Best used inside the @link GC_SELECT @endlink macro,
/// but can also be used to initialize cases for your own array to use with @link gc_select @endlink.
/// @param chan The channel to receive on
/// @param destination The pointer to where to place the received data
#define GC_RECEIVE_CASE(chan, destination) \
    ((gc_select_case){ .channel = (chan), .direction = GC_CASE_RECEIVE, .data = (destination) })

/// Macro constructor for a select case
/// @details Creates a Send case for a select. Best used inside the @link GC_SELECT @endlink macro,
/// but can also be used to initialize cases for your own array to use with @link gc_select @endlink, as
/// long as they are in the same block. Supports r-values and loop-iteration-scoped variables.
/// @param chan The channel to send data into.
/// @param value The data to send. Does not have to be a pointer anymore (passing a pointer makes it send
/// a pointer).
#define GC_SEND_CASE(chan, value) \
    ((gc_select_case){ .channel = (chan), .direction = GC_CASE_SEND, .data = &(typeof(value)){ (value) } })

/// Send data into the channel using a macro. Allows you to send rvalues and loop-iteration-scoped
/// variables without keeping them alive manually.
/// @details Uses direct handoff when possible instead of storing the data in the buffer.
/// Unbuffered channels only use direct handoff
/// @param channel The channel to send data into.
/// @param data The data to send. Does not have to be a pointer anymore (passing a pointer makes it send
/// a pointer).
/// @return GC_CHANNEL_OK on success, GC_CHANNEL_CLOSED if the channel was closed
#define GC_SEND(channel, data) \
    gc_send((channel), &(typeof(data)){ (data) })

/// Run a function upon exiting a scope. Used with @link GC_GO_DECLARE @endlink to allow passing
/// multiple arguments to the deferred function. See @link GC_DEFER @endlink for more details.
/// @param fn The function to run upon exiting the scope. Must have a wrapper
/// declared with @link GC_GO_DECLARE @endlink.
/// @param ... The argument(s) for said function.
#define GC_DEFER_ARGS(fn, ...) \
    GC_DEFER_ARGS_IMPL(fn, GC_UNIQUE(gc_defer_args), GC_UNIQUE(gc_defer_wrapper), __VA_ARGS__)

#define GC_DEFER_ARGS_IMPL(fn, args_name, wrapper_name, ...) \
    fn##_gc_pack args_name = { __VA_ARGS__ }; \
    __attribute__((cleanup(gc_defer_execute))) \
    gc_defer wrapper_name = { .function = fn##_gc_call, .arg = &args_name }

#endif //GOCONC_SUGAR_MACROS_H
