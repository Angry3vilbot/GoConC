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

#ifndef GOCONC_STACK_H
#define GOCONC_STACK_H
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    void *alloc_base;  // Start of the whole allocation of the stack (including the guard pages)
    size_t alloc_size; // The size of the whole allocation
    void *stack_base;  // The lowest address of the usable stack area, above the guard pages
    size_t stack_size; // The size of the usable stack area
    bool in_slab; // Is it part of a slab
} gc_stack;

int gc_stack_allocate(gc_stack *stack, size_t usable_size);
void gc_stack_free(gc_stack *stack);

#endif //GOCONC_STACK_H
