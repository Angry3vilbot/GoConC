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
#include "goconc/defer.h"
// Test that the defer functionality works as intended

void defer_free(void* args) {
    char* buf = malloc(4096);
    GC_DEFER_FREE(buf);
    buf[0] = 'a';
    buf[1] = 'b';
    buf[2] = 'c';
    buf[3] = '\n';
    buf[4] = '\0';
    fprintf(stderr, "%s", buf);
}

void defer_done(void* args) {
    gc_waitgroup* wg = args;
    GC_DEFER_DONE(wg);
    // Do stuff
    fprintf(stderr, "Doing stuff...\n");
    gc_sleep(3 * GC_SECOND);
    fprintf(stderr, "Done!\n");
}

void func(void* args) {
    int arg = *(int*)args;
    GC_DEFER_FREE(args);

    fprintf(stderr, "func: I run after defer_func exits. %d\n", arg);
}

void defer_func(void* args) {
    int* arg = malloc(sizeof(int));
    *arg = 192;
    GC_DEFER(func, arg);
    fprintf(stderr, "defer_func: func runs after me. %d\n", *arg / 2);
    gc_sleep(5 * GC_SECOND);
}

void defer_loop_func(void* args) {
    fprintf(stderr, "Hello World\n");
}

void defer_loop(void* args) {
    for (int i = 0; i < 10; i++) {
        GC_DEFER(defer_loop_func, nullptr);
        fprintf(stderr, "I run in a loop ");
    }
}

void user_main(void* args) {
    // Test deferring a wg_done
    gc_waitgroup* wg = gc_wg_make();
    gc_wg_add(wg, 10);
    for (int i = 0; i < 10; i++) {
        gc_go(defer_done, wg);
    }
    fprintf(stderr, "Waiting for the goroutines to be done.\n");
    gc_wg_wait(wg);
    fprintf(stderr, "Done waiting.\n");
    // Test deferring freeing a malloc/calloc-allocated buffer
    gc_go(defer_free, nullptr);
    gc_Gosched();
    // Test deferring a custom function
    gc_go(defer_func, nullptr);
    gc_Gosched();
    // Test deferring a function inside of a loop
    gc_go(defer_loop, nullptr);
    gc_Gosched();
    // Cleanup. Could also be done with a defer.
    gc_wg_free(wg);
}

int main() {
    gc_go(user_main, nullptr);
    gc_run();

    return 0;
}
