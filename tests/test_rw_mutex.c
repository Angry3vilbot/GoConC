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
#include <time.h>

#include "goconc.h"
// Test that the RWMutex functionality works as intended

typedef struct reader_args {
    int index;
    gc_rw_mutex* lock;
} reader_args;
void reader(void* args) {
    reader_args* arg = args;

    gc_rw_mutex_Rlock(arg->lock);
    // Critical Section
    fprintf(stderr, "reader start %d\n", arg->index);
    gc_sleep(1 * GC_SECOND);
    fprintf(stderr, "reader end %d\n", arg->index);
    // end
    gc_rw_mutex_Runlock(arg->lock);
}

typedef struct writer_args {
    int index;
    gc_rw_mutex* lock;
} writer_args;
void writer(void* args) {
    writer_args* arg = args;

    gc_rw_mutex_lock(arg->lock);
    // Critical Section
    fprintf(stderr, "writer start %d\n", arg->index);
    gc_sleep(1 * GC_SECOND);
    fprintf(stderr, "writer end %d\n", arg->index);
    // end
    gc_rw_mutex_unlock(arg->lock);
}

int main() {
    gc_rw_mutex lock = GC_RWMUTEX_INIT;
    srand(time(nullptr));

    writer_args* wargs = malloc(sizeof(writer_args) * 100);
    reader_args* rargs = malloc(sizeof(reader_args) * 100);
    for (int i = 0; i < 100; i++) {
        int choice = rand() % 6;
        if (choice == 0) {
            wargs[i].index = i;
            wargs[i].lock = &lock;
            gc_go(writer, &wargs[i]);
        }
        else {
            rargs[i].index = i;
            rargs[i].lock = &lock;
            gc_go(reader, &rargs[i]);
        }
    }
    gc_run();

    free(wargs);
    free(rargs);
    return 0;
}