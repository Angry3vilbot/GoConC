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

#ifndef GOCONC_RW_MUTEX_H
#define GOCONC_RW_MUTEX_H
#define GC_RWMUTEX_SIZE 32  // The amount of bytes reserved for the rw mutex implementation (with headroom)

/// Reader-Writer Mutex lock
/// @warning Do NOT copy/pass by value, it will corrupt the wait queue
typedef struct gc_rw_mutex {
    // Byte-Aligned reserved field for the opaque implementation
    _Alignas(16) unsigned char opaque[GC_RWMUTEX_SIZE];
} gc_rw_mutex;

/// Lock rwlock for reading
/// @param rwlock The rw mutex to lock
void gc_rw_mutex_Rlock(gc_rw_mutex *rwlock);

/// Undo one reader lock on rwlock. Does not affect any other reader locks.
/// @param rwlock The rw mutex to undo the lock on
void gc_rw_mutex_Runlock(gc_rw_mutex *rwlock);

/// Try to lock rwlock for reading and report the result
/// @note There are very few cases when one would legitimately need to use this.
/// @param rwlock The rw mutex to try locking
/// @return <code>true</code> on success, <code>false</code> if it would be blocked
bool gc_rw_mutex_tryRlock(gc_rw_mutex *rwlock);

/// Lock rwlock for writing. If the lock is already locked for any operation,
/// it blocks until the lock is completely free.
/// @param rwlock The rw mutex to lock
void gc_rw_mutex_lock(gc_rw_mutex *rwlock);

/// Unlock rwlock for reading/writing
/// @note A locked Mutex can be unlocked by a different goroutine than the one that locked it.
/// @param rwlock The rw mutex to unlock
void gc_rw_mutex_unlock(gc_rw_mutex *rwlock);

/// Try to lock rwlock for writing and report the result
/// @note There are very few cases when one would legitimately need to use this
/// @param rwlock The rw mutex to try locking
/// @return <code>true</code> on success, <code>false</code> if it would be blocked
bool gc_rw_mutex_trylock(gc_rw_mutex *rwlock);
// Initializer for readability
#define GC_RWMUTEX_INIT {{0}}

#endif //GOCONC_RW_MUTEX_H
