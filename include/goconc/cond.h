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

#ifndef GOCONC_COND_H
#define GOCONC_COND_H
#define GC_COND_SIZE 16 // The amount of bytes reserved for the cond implementation
#include "mutex.h"
#include "rw_mutex.h"

/// Condition Variable
/// @details Works as a rendezvous point for goroutines waiting for or announcing the occurrence of an event.
/// For many simple cases a channel will be much easier to use, with a send corresponding to a signal and
/// a close corresponding to a broadcast.
/// \n\n Unlike Go, the struct does not hold a reference to the Mutex/RWMutex lock. Instead, it is passed
/// into the specific wait function and unlocked/relocked by it. You may create a custom wrapper
/// struct to hold both at once for easier usage.
/// @warning Do NOT copy/pass by value, it will corrupt the wait queue
typedef struct gc_cond {
    // Byte-Aligned reserved field for the opaque implementation
    _Alignas(8) unsigned char opaque[GC_COND_SIZE];
} gc_cond;

/// Unlocks the provided @link gc_mutex @endlink before parking the goroutine.
/// Once it is woken up by a signal/broadcast, it relocks the lock again.
/// @param cond The <code>gc_cond</code> to wait on
/// @param mutex The mutex lock to use for waiting
void gc_cond_wait_mutex(gc_cond* cond, gc_mutex* mutex);

/// Unlocks the provided @link gc_rw_mutex @endlink as a Writer before parking the goroutine.
/// Once it is woken up by a signal/broadcast, it relocks the lock again as a Writer lock.
/// @param cond The <code>gc_cond</code> to wait on
/// @param rwlock The RWMutex lock to use for waiting, locked as a writer.
void gc_cond_wait_rw_mutex(gc_cond* cond, gc_rw_mutex* rwlock);

/// Unlocks the provided @link gc_rw_mutex @endlink as a Reader before parking the goroutine.
/// Once it is woken up by a signal/broadcast, it relocks the lock again as a Reader lock.
/// @param cond The <code>gc_cond</code> to wait on
/// @param rwlock The RWMutex lock to use for waiting, locked as a reader.
void gc_cond_wait_rw_mutex_Rlock(gc_cond* cond, gc_rw_mutex* rwlock);

/// Wakes up one goroutine waiting on the condition variable, if there are any.
/// The caller is not required to hold the lock before signalling.
/// @param cond The <code>gc_cond</code> to signal on
void gc_cond_signal(gc_cond* cond);

/// Wakes up all goroutines waiting on the condition variable.
/// The caller is not required to hold the lock before signalling.
/// @param cond The <code>gc_cond</code> to broadcast on
void gc_cond_broadcast(gc_cond* cond);
// Initializer for readability
#define GC_COND_INIT {{0}}

#endif //GOCONC_COND_H
