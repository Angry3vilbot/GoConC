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
#include <goconc.h>
#include <stdio.h>

#include "goconc/defer.h"
#include "goconc/sugar_macros.h"
// Test that the syntactic sugar macros work as intended

void deferred_function(int num1, int num2) {
    fprintf(stderr, "Deferred function called.\n");
    fprintf(stderr, "Arguments: %d, %d\n", num1, num2);
    assert(num1 == 100);
    assert(num2 == 20);
}
GC_GO_DECLARE(deferred_function, int, int)

void deferrer(int num1, int num2) {
    GC_DEFER_ARGS(deferred_function, num1 + 1, num2 + 2);
    fprintf(stderr, "This is the Deferrer.\n");
    fprintf(stderr, "Arguments: %d, %d\n", num1, num2);
    assert(num1 == 99);
    assert(num2 == 18);
    fprintf(stderr, "After this line is the deferred function.\n");
}
GC_GO_DECLARE(deferrer, int, int)

void sender(gc_channel* chan) {
    GC_SEND(chan, 123456);
}
GC_GO_DECLARE(sender, gc_channel*);

void selector(gc_channel* in, gc_channel* out) {
    int recv;
    switch (GC_SELECT(GC_SEND_CASE(out, 1234), GC_RECEIVE_CASE(in, &recv))) {
        case 0:
            fprintf(stderr, "Sent data somehow?\n");
            abort();
        case 1:
            fprintf(stderr, "Received data successfully: %d.\n", recv);
            assert(recv == 123456);
            break;
        default:
            fprintf(stderr, "Default case fired for some reason?\n");
            abort();
    }
}
GC_GO_DECLARE(selector, gc_channel*, gc_channel*)

void worker(int idx) {
    fprintf(stderr, "Hello World: %d\n", idx);
}
GC_GO_DECLARE(worker, int);

int main() {
    for (int i = 0; i < 10; i++) {
        GC_GO(worker, i);
    }
    gc_run();

    gc_channel* in_channel = gc_make(sizeof(int), 0);
    gc_channel* out_channel = gc_make(sizeof(int), 0);
    GC_GO(selector, in_channel, out_channel);
    GC_GO(sender, in_channel);
    gc_run();

    GC_GO(deferrer, 99, 18);
    gc_run();

    gc_free(in_channel);
    gc_free(out_channel);
    return 0;
}