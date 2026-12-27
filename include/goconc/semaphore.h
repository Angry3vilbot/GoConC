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

#ifndef GOCONC_SEMAPHORE_H
#define GOCONC_SEMAPHORE_H
#define GC_SEMAPHORE_SIZE 28  // The amount of bytes reserved for the semaphore implementation (with headroom)
#include <stdbool.h>

typedef struct gc_semaphore {
    // Do not touch!
    _Alignas(8) int _size;
    // reserved field for the opaque implementation
     unsigned char opaque[GC_SEMAPHORE_SIZE];
} gc_semaphore;

/// Create a weighted semaphore with the given max weight
/// @param n The number of permits the semaphore will hold
#define GC_SEMAPHORE_INIT(n) { ._size = (n) }

/// Initialise a semaphore to have the given weight
/// Use it once after declaring the local variable. For a global variable use the
/// @link GC_SEMAPHORE_INIT @endlink macro.
/// @param sem The semaphore to initialise
/// @param n The number of permits the semaphore will hold
void gc_semaphore_init(gc_semaphore* sem, int n);

/// Acquire the semaphore with a non-negative weight of n, blocking until resources are available.
/// @param semaphore The semaphore to acquire from
/// @param n The amount of permits to acquire
void gc_semaphore_acquire(gc_semaphore* semaphore, int n);

/// Release n permits of a given semaphore.
/// @param semaphore The semaphore to release
/// @param n The amount of permits to release
void gc_semaphore_release(gc_semaphore* semaphore, int n);

/// Acquire the semaphore with a non-negative weight of n without blocking.
/// Failure leaves the semaphore unchanged.
/// @param semaphore The semaphore to acquire from
/// @param n The amount of permits to acquire
/// @return <code>true</code> on success, <code>false</code> on failure
bool gc_semaphore_try_acquire(gc_semaphore* semaphore, int n);
#endif //GOCONC_SEMAPHORE_H
