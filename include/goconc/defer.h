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

#ifndef GOCONC_DEFER_H
#define GOCONC_DEFER_H
#include <stdlib.h>

#include "fd.h"
#include "mutex.h"
#include "waitgroup.h"
#include "util_macros.h"

#if !defined(__GNUC__)
#   error "gc_defer requires GCC or Clang for __attribute__((cleanup)). Hope and pray that C26 adds official defer."
#endif

typedef struct gc_defer {
    void (*function)(void*);
    void* arg;
} gc_defer;

/// Runs the deferred function via the cleanup attribute with the given argument.
/// @param defer The gc_defer struct containing the function to run and its argument
static void gc_defer_execute(gc_defer* defer) {
    if (defer->function) defer->function(defer->arg);
}

/// Run a function upon exiting a scope. Similar to how defer works in Go, except for a few big differences.
/// 1. It's block-scoped instead of function-scoped. This means that a GC_DEFER will run upon the execution
/// leaving a statement if it's placed in one.
/// 2. 1. means that it will run every loop iteration.
/// 3. It cannot capture variables, so you have to pass in a pointer. Not an issue in most cases.
/// 4. If you reallocate a e.g. char buffer, defer will still see the old pointer, since the argument
/// is only evaluated once. Pass a pointer to the pointer instead, or, if using it for freeing, use the
/// provided dedicated <code>GC_DEFER_FREE_PTR</code>.
/// @note <code>longjmp</code>, <code>exit</code> and <code>abort</code> will not run the deferred functions.\n
/// @note If you want to defer a function using the syntactic sugar version of <code>gc_go</code> (i.e. with multiple arguments),
/// use @link GC_DEFER_ARGS @endlink instead.
#define GC_DEFER(fn, arg) gc_defer GC_UNIQUE(gc_defer_) \
    __attribute__((cleanup(gc_defer_execute))) = { fn, arg }

// Dedicated functions for common uses of defer
static void gc_defer_unlock_(void* mutex) { gc_mutex_unlock(mutex); }
#define GC_DEFER_UNLOCK(mutex) GC_DEFER(gc_defer_unlock_, mutex)

static void gc_defer_free_(void* p) { free(p); }
#define GC_DEFER_FREE(ptr) GC_DEFER(gc_defer_free_, ptr)

static void gc_defer_free_ptr_(void* p) {
    void** pointer_to_p = p;
    free(pointer_to_p);
}
#define GC_DEFER_FREE_PTR(ptr) GC_DEFER(gc_defer_free_ptr, ptr)

static void gc_defer_wg_done_(void* wg) { gc_wg_done(wg); }
#define GC_DEFER_DONE(wg) GC_DEFER(gc_defer_wg_done_, wg)

static void gc_defer_fd_close_(void* fd) { gc_fd_close(fd); }
#define GC_DEFER_FD_CLOSE(fd) GC_DEFER(gc_defer_fd_close_, fd)

static void gc_defer_rw_unlock_(void* rwlock) { gc_rw_mutex_unlock(rwlock); }
#define GC_DEFER_RW_UNLOCK(rwlock) GC_DEFER(gc_defer_rw_unlock_, rwlock)

static void gc_defer_rw_Runlock_(void* rwlock) { gc_rw_mutex_Runlock(rwlock); }
#define GC_DEFER_RW_RUNLOCK(rwlock) GC_DEFER(gc_defer_rw_Runlock_, rwlock)

static void gc_defer_semaphore_release_(void* sem, int count) { gc_semaphore_release(sem, count); }
#define GC_DEFER_SEMAPHORE_RELEASE(sem, count) GC_DEFER(gc_defer_semaphore_release_, sem, count)

#endif //GOCONC_DEFER_H
