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

#include <stdio.h>
#include <stdlib.h>

#include "cond_p.h"
#include "scheduler_p.h"

/// Convert the gc_cond into a gc_cond_impl for use in functions
/// @param c The public gc_cond
/// @return The private gc_cond_impl
static gc_cond_impl* impl(gc_cond *c) {
    return (gc_cond_impl *)c;
}

void gc_cond_wait_mutex(gc_cond* cond, gc_mutex* mutex) {
    if (cond == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_wait_mutex: cond is nullptr\n");
        abort();
    }
    if (mutex == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_wait_mutex: mutex is nullptr\n");
        abort();
    }
    gc_cond_impl* c = impl(cond);
    gc_cond_wait_mutex_impl(c, mutex);
}
void gc_cond_wait_mutex_impl(gc_cond_impl* cond, gc_mutex* mutex) {
    // Unlock the lock
    gc_mutex_unlock(mutex);
    // Enqueue and park until a signal wakes us up
    gc_scheduler* scheduler = gc_sched_get();
    // Create a waiter
    gc_waiter waiter = {
        .goroutine = scheduler->current,
        .next = nullptr,
        .data = nullptr,
        .direction = GC_WAITER_RECEIVE // Unused
    };
    // Enqueue the waiter
    gc_wait_queue_enqueue(&cond->wait_queue, &waiter);
    gc_park();
    // We have been woken up, relock the mutex before proceeding
    gc_mutex_lock(mutex);
}

void gc_cond_wait_rw_mutex(gc_cond* cond, gc_rw_mutex* rwlock) {
    if (cond == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_wait_rw_mutex: cond is nullptr\n");
        abort();
    }
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_wait_rw_mutex: rwlock is nullptr\n");
        abort();
    }
    gc_cond_impl* c = impl(cond);
    gc_cond_wait_rw_mutex_impl(c, rwlock);
}
void gc_cond_wait_rw_mutex_impl(gc_cond_impl* cond, gc_rw_mutex* rwlock) {
    // Unlock the lock
    gc_rw_mutex_unlock(rwlock);
    // Enqueue and park until a signal wakes us up
    gc_scheduler* scheduler = gc_sched_get();
    // Create a waiter
    gc_waiter waiter = {
        .goroutine = scheduler->current,
        .next = nullptr,
        .data = nullptr,
        .direction = GC_WAITER_RECEIVE // Unused
    };
    // Enqueue the waiter
    gc_wait_queue_enqueue(&cond->wait_queue, &waiter);
    gc_park();
    // We have been woken up, relock the mutex before proceeding
    gc_rw_mutex_lock(rwlock);
}

void gc_cond_wait_rw_mutex_Rlock(gc_cond* cond, gc_rw_mutex* rwlock) {
    if (cond == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_wait_rw_mutex_Rlock: cond is nullptr\n");
        abort();
    }
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_wait_rw_mutex_Rlock: rwlock is nullptr\n");
        abort();
    }
    gc_cond_impl* c = impl(cond);
    gc_cond_wait_rw_mutex_impl(c, rwlock);
}
void gc_cond_wait_rw_mutex_Rlock_impl(gc_cond_impl* cond, gc_rw_mutex* rwlock) {
    // Unlock the lock
    gc_rw_mutex_Runlock(rwlock);
    // Enqueue and park until a signal wakes us up
    gc_scheduler* scheduler = gc_sched_get();
    // Create a waiter
    gc_waiter waiter = {
        .goroutine = scheduler->current,
        .next = nullptr,
        .data = nullptr,
        .direction = GC_WAITER_RECEIVE // Unused
    };
    // Enqueue the waiter
    gc_wait_queue_enqueue(&cond->wait_queue, &waiter);
    gc_park();
    // We have been woken up, relock the mutex before proceeding
    gc_rw_mutex_Rlock(rwlock);
}

void gc_cond_signal(gc_cond* cond) {
    if (cond == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_signal: cond is nullptr\n");
        abort();
    }
    gc_cond_impl* c = impl(cond);
    gc_cond_signal_impl(c);
}
void gc_cond_signal_impl(gc_cond_impl* cond) {
    // Dequeue and ready one waiter, if there is one
    gc_waiter* waiter = gc_wait_queue_dequeue(&cond->wait_queue);
    if (waiter != nullptr) {
        gc_ready(waiter->goroutine);
    }
}

void gc_cond_broadcast(gc_cond* cond) {
    if (cond == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_cond_broadcast: cond is nullptr\n");
        abort();
    }
    gc_cond_impl* c = impl(cond);
    gc_cond_broadcast_impl(c);
}
void gc_cond_broadcast_impl(gc_cond_impl* cond) {
    // Dequeue and ready waiters until the queue is empty
    while (!gc_wait_queue_isEmpty(&cond->wait_queue)) {
        gc_waiter* waiter = gc_wait_queue_dequeue(&cond->wait_queue);
        gc_ready(waiter->goroutine);
    }
}