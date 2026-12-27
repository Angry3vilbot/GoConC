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

#ifndef GOCONC_COND_P_H
#define GOCONC_COND_P_H
#include "waiter.h"
#include "goconc/cond.h"
#include "goconc/mutex.h"
#include "goconc/rw_mutex.h"

typedef struct gc_cond_impl {
    gc_wait_queue wait_queue;
} gc_cond_impl;

void gc_cond_wait_mutex_impl(gc_cond_impl* cond, gc_mutex* mutex);
void gc_cond_wait_rw_mutex_impl(gc_cond_impl* cond, gc_rw_mutex* rwlock);
void gc_cond_wait_rw_mutex_Rlock_impl(gc_cond_impl* cond, gc_rw_mutex* rwlock);
void gc_cond_signal_impl(gc_cond_impl* cond);
void gc_cond_broadcast_impl(gc_cond_impl* cond);

static_assert(sizeof(gc_cond_impl) <= GC_COND_SIZE, "GC_COND_SIZE is too small, make it larger");
static_assert(_Alignof(gc_cond_impl) <= _Alignof(gc_cond), "Cond struct alignment is wrong");

#endif //GOCONC_COND_P_H
