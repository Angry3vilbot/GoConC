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

#include "goconc.h"
// Test that the semaphore functionality works as intended

void worker(void* args) {
    gc_semaphore* sem = args;
    fprintf(stderr, "Entering the critical section, trying to acquire the semaphore\n");
    gc_semaphore_acquire(sem, 1);
    fprintf(stderr, "I am inside the critical section\n");
    for (int i = 0; i < 10; i++) {
        fprintf(stderr, ".");
        gc_Gosched();
    }
    fprintf(stderr, "\nLeaving the critical section. Releasing the semaphore\n");
    gc_semaphore_release(sem, 1);
}

int main() {
    gc_semaphore semaphore = GC_SEMAPHORE_INIT(1);

    gc_go(worker, &semaphore);
    gc_go(worker, &semaphore);
    gc_run();

    return 0;
}