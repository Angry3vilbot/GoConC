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

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "rw_mutex_p.h"
#include "scheduler_p.h"

/// Convert the gc_rw_mutex into a gc_rw_mutex_impl for use in functions
/// @param m The public gc_rw_mutex
/// @return The private gc_rw_mutex_impl
static gc_rw_mutex_impl* impl(gc_rw_mutex *m) {
    return (gc_rw_mutex_impl *)m;
}

void gc_rw_mutex_Rlock(gc_rw_mutex *rwlock) {
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_Rlock: rwlock is null\n");
        abort();
    }
    gc_rw_mutex_impl* lock = impl(rwlock);
    gc_rw_mutex_Rlock_impl(lock);
}
void gc_rw_mutex_Rlock_impl(gc_rw_mutex_impl* rwlock) {
    // If the lock is not claimed by a writer, and the queue is empty, we can proceed
    if (!rwlock->hasWriter && gc_wait_queue_isEmpty(&rwlock->serviceQueue)) {
        rwlock->readerCount++;
        return;
    }
    gc_scheduler* scheduler = gc_sched_get();
    // Otherwise, we block since either a writer has claimed the lock already,
    // or there's a writer waiting in the queue and we don't want to starve it.
    // Create a waiter
    gc_waiter waiter = {
        .goroutine = scheduler->current,
        .next = nullptr,
        .data = nullptr,
        .direction = GC_WAITER_RECEIVE
    };
    // Enqueue the waiter
    gc_wait_queue_enqueue(&rwlock->serviceQueue, &waiter);
    gc_park();
}

void gc_rw_mutex_Runlock(gc_rw_mutex *rwlock) {
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_Runlock: rwlock is null\n");
        abort();
    }
    gc_rw_mutex_impl* lock = impl(rwlock);
    gc_rw_mutex_Runlock_impl(lock);
}
void gc_rw_mutex_Runlock_impl(gc_rw_mutex_impl* rwlock) {
    // Unlocking an unlocked lock is a usage error
    if (rwlock->readerCount <= 0) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_Runlock on an unlocked rw_mutex\n");
        abort();
    }
    // Release one reader lock on the mutex
    rwlock->readerCount--;
    // If this was the last reader, admit a new writer
    if (rwlock->readerCount == 0) {
        gc_waiter* writer = gc_wait_queue_dequeue(&rwlock->serviceQueue);
        if (writer == nullptr) return;
        // A reader can only ever end up dequeuing a writer
        assert(writer->direction == GC_WAITER_SEND);
        rwlock->hasWriter = true;
        gc_ready(writer->goroutine);
    }
}

bool gc_rw_mutex_tryRlock(gc_rw_mutex *rwlock) {
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_tryRlock: rwlock is null\n");
        abort();
    }
    gc_rw_mutex_impl* lock = impl(rwlock);
    return gc_rw_mutex_tryRlock_impl(lock);
}
bool gc_rw_mutex_tryRlock_impl(gc_rw_mutex_impl* rwlock) {
    // If the lock is not claimed by a writer, and the queue is empty, we can proceed
    if (!rwlock->hasWriter && gc_wait_queue_isEmpty(&rwlock->serviceQueue)) {
        rwlock->readerCount++;
        return true;
    }
    // Otherwise, we would block since either a writer has claimed the lock already,
    // or there's a writer waiting in the queue and we don't want to starve it.
    return false;
}

void gc_rw_mutex_lock(gc_rw_mutex *rwlock) {
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_lock: rwlock is null\n");
        abort();
    }
    gc_rw_mutex_impl* lock = impl(rwlock);
    gc_rw_mutex_lock_impl(lock);
}
void gc_rw_mutex_lock_impl(gc_rw_mutex_impl* rwlock) {
    // If the lock has no active readers or writers, we can proceed
    if (rwlock->readerCount == 0 && !rwlock->hasWriter) {
        rwlock->hasWriter = true;
        return;
    }
    gc_scheduler* scheduler = gc_sched_get();
    // Otherwise, we block since the lock is already claimed
    // Create a waiter
    gc_waiter waiter = {
        .goroutine = scheduler->current,
        .next = nullptr,
        .data = nullptr,
        .direction = GC_WAITER_SEND
    };
    // Enqueue the waiter
    gc_wait_queue_enqueue(&rwlock->serviceQueue, &waiter);
    gc_park();
}

void gc_rw_mutex_unlock(gc_rw_mutex *rwlock) {
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_unlock: rwlock is null\n");
        abort();
    }
    gc_rw_mutex_impl* lock = impl(rwlock);
    gc_rw_mutex_unlock_impl(lock);
}
void gc_rw_mutex_unlock_impl(gc_rw_mutex_impl* rwlock) {
    // Unlocking an unlocked lock is a usage error
    if (!rwlock->hasWriter) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_unlock on an unlocked rw_mutex\n");
        abort();
    }
    // Release the lock
    rwlock->hasWriter = false;
    // Give the lock to a writer/chain of readers, if there is one
    gc_waiter* first = gc_wait_queue_dequeue(&rwlock->serviceQueue);
    if (first == nullptr) return;
    // If the first waiter is a writer, give it the lock and leave
    if (first->direction == GC_WAITER_SEND) {
        rwlock->hasWriter = true;
        gc_ready(first->goroutine);
        return;
    }
    // Otherwise, admit a chain of readers including this one
    if (first->direction == GC_WAITER_RECEIVE) {
        rwlock->readerCount++;
        gc_ready(first->goroutine);
        // Dequeue in a loop until we encounter a writer or run out of waiters
        while (!gc_wait_queue_isEmpty(&rwlock->serviceQueue)
            && gc_wait_queue_peek(&rwlock->serviceQueue)->direction != GC_WAITER_SEND) {
                gc_waiter* reader = gc_wait_queue_dequeue(&rwlock->serviceQueue);
                rwlock->readerCount++;
                gc_ready(reader->goroutine);
        }
    }
}

bool gc_rw_mutex_trylock(gc_rw_mutex *rwlock) {
    if (rwlock == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_rw_mutex_trylock: rwlock is null\n");
        abort();
    }
    gc_rw_mutex_impl* lock = impl(rwlock);
    return gc_rw_mutex_trylock_impl(lock);
}
bool gc_rw_mutex_trylock_impl(gc_rw_mutex_impl* rwlock) {
    // If the lock has no active readers or writers, we can proceed
    if (rwlock->readerCount == 0 && !rwlock->hasWriter) {
        rwlock->hasWriter = true;
        return true;
    }
    // Otherwise, we would block since the lock is already claimed
    return false;
}