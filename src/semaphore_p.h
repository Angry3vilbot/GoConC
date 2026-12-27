//
// Created by Mykhailo on 24.12.2026.
//

#ifndef GOCONC_SEMAPHORE_P_H
#define GOCONC_SEMAPHORE_P_H
#include "waiter.h"
#include "goconc/semaphore.h"

#include <stdbool.h>

typedef struct gc_semaphore_impl {
    int size;
    int current;
    gc_wait_queue wait_queue;
} gc_semaphore_impl;

void gc_semaphore_acquire_impl(gc_semaphore_impl* sem, int n);
void gc_semaphore_release_impl(gc_semaphore_impl* sem, int n);
bool gc_semaphore_try_acquire_impl(gc_semaphore_impl* sem, int n);

static_assert(sizeof(gc_semaphore_impl) <= GC_SEMAPHORE_SIZE, "GC_SEMAPHORE_SIZE is too small, make it larger");
static_assert(_Alignof(gc_semaphore_impl) <= _Alignof(gc_semaphore), "Semaphore struct alignment is wrong");

#endif //GOCONC_SEMAPHORE_P_H
