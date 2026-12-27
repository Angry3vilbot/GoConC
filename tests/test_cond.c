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

#include "goconc.h"
// Test that the condition variable functionality works as intended

int counter = 0;
bool ready = false;

typedef struct args {
    gc_cond* cond;
    gc_mutex* mutex;
} args;

void signaller(void* arg) {
    args* a = arg;

    gc_sleep(GC_SECOND);
    gc_mutex_lock(a->mutex);
    gc_Gosched();
    counter++;
    gc_Gosched();
    assert(counter == 1);
    ready = true;
    gc_cond_signal(a->cond);
    gc_mutex_unlock(a->mutex);
}

void waiter(void* arg) {
    args* a = arg;

    gc_mutex_lock(a->mutex);
    while (!ready) {
        fprintf(stderr, "Waiting...\n");
        gc_cond_wait_mutex(a->cond, a->mutex);
    }
    fprintf(stderr, "Ready to work.\n");
    counter++;
    assert(counter == 2);
    gc_mutex_unlock(a->mutex);
}

int main() {
    gc_mutex mutex = GC_MUTEX_INIT;
    gc_cond cond = GC_COND_INIT;

    args arg = { .cond = &cond, .mutex = &mutex };

    gc_go(waiter, &arg);
    gc_go(signaller, &arg);
    gc_run();

    return 0;
}