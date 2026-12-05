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

#include "stack.h"
// Test that stack slab allocation works as intended. Verify the number of mmaps via strace

int main() {
    gc_stack* stacks = calloc(5000, sizeof(gc_stack));

    for (int i = 0; i < 5000; i++) {
        if (gc_stack_allocate(&stacks[i], 64 * 1024) != 0) {
            fprintf(stderr, "gc_stack_allocate() failed: stack %d\n", i);
            abort();
        }

        volatile unsigned char *m = stacks[i].stack_base;
        m[0] = (unsigned char)i;
        m[stacks[i].stack_size - 1] = (unsigned char)~i;
    }

    for (int i = 0; i < 5000; i++) {
        gc_stack_free(&stacks[i]);
    }

    for (int i = 0; i < 5000; i++) {
        if (gc_stack_allocate(&stacks[i], 64 * 1024) != 0) {
            fprintf(stderr, "gc_stack_allocate() failed: stack %d\n", i);
            abort();
        }

        volatile unsigned char *m = stacks[i].stack_base;
        m[0] = (unsigned char)i;
        m[stacks[i].stack_size - 1] = (unsigned char)~i;
    }

    for (int i = 0; i < 5000; i++) {
        gc_stack_free(&stacks[i]);
    }

    free(stacks);

    return 0;
}