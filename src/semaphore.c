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

#include "semaphore.h"

#include "scheduler_p.h"
#include "semaphore_p.h"

/// Convert the gc_semaphore into a gc_semaphore_impl for use in functions
/// @param sem The public gc_semaphore
/// @return The private gc_semaphore_impl
static gc_semaphore_impl* impl(gc_semaphore *sem) {
    return (gc_semaphore_impl *)sem;
}

void gc_semaphore_init(gc_semaphore* sem, int n) {
    if (sem == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_init: sem is nullptr\n");
        abort();
    }
    sem->_size = n;
}

void gc_semaphore_acquire(gc_semaphore* semaphore, int n) {
    if (semaphore == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_acquire: semaphore is null\n");
        abort();
    }
    gc_semaphore_impl* sem = impl(semaphore);
    gc_semaphore_acquire_impl(sem, n);
}
void gc_semaphore_acquire_impl(gc_semaphore_impl* semaphore, int n) {
    // Acquiring negative permits is an error
    if (n < 0) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_acquire: n < 0\n");
        abort();
    }
    gc_scheduler* scheduler = gc_sched_get();
    // If we have enough free permits and no one in the wait queue, claim the requested number of permits
    if (semaphore->size - semaphore->current >= n && gc_wait_queue_isEmpty(&semaphore->wait_queue)) {
        semaphore->current += n;
        return;
    }
    // If n is dumb, i.e. more than the semaphore's size, block forever
    if (n > semaphore->size) {
        gc_park();
    }
    // Otherwise, enqueue and park
    // Create a waiter
    gc_waiter waiter = {
        .goroutine = scheduler->current,
        .next = nullptr,
        .data = &n,
        .direction = GC_WAITER_RECEIVE // Unused
    };
    // Enqueue the waiter
    gc_wait_queue_enqueue(&semaphore->wait_queue, &waiter);
    gc_park();
}

void gc_semaphore_release(gc_semaphore* semaphore, int n) {
    if (semaphore == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_release: semaphore is null\n");
        abort();
    }
    gc_semaphore_impl* sem = impl(semaphore);
    gc_semaphore_release_impl(sem, n);
}
void gc_semaphore_release_impl(gc_semaphore_impl* sem, int n) {
    // Releasing negative permits is an error
    if (n < 0) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_release: n < 0\n");
        abort();
    }
    sem->current -= n;
    if (sem->current < 0) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_release: released more than held\n");
        abort();
    }
    // Notify any waiters and claim their requested permits
    while (true) {
        // Peek at the top waiter
        gc_waiter* top = gc_wait_queue_peek(&sem->wait_queue);
        if (top == nullptr) {
            // No more waiters remain, or none were there in the first place
            return;
        }
        // Check if there are enough permits for the waiter
        int* req = top->data;
        if (*req > sem->size - sem->current) {
            // Not enough tokens for the waiter. Leave all waiters locked to not starve large requests.
            return;
        }
        // Claim the permits
        sem->current += *req;
        gc_wait_queue_remove(&sem->wait_queue, top);
        gc_ready(top->goroutine);
    }
}

bool gc_semaphore_try_acquire(gc_semaphore* semaphore, int n) {
    if (semaphore == nullptr) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_try_acquire: semaphore is null\n");
        abort();
    }
    gc_semaphore_impl* sem = impl(semaphore);
    return gc_semaphore_try_acquire_impl(sem, n);
}
bool gc_semaphore_try_acquire_impl(gc_semaphore_impl* sem, int n) {
    // Acquiring negative permits is an error
    if (n < 0) {
        fprintf(stderr, "GoConC Fatal Error: gc_semaphore_try_acquire: n < 0\n");
        abort();
    }
    bool success = sem->size - sem->current >= n && gc_wait_queue_isEmpty(&sem->wait_queue);
    if (success) {
        sem->current += n;
    }
    return success;
}
