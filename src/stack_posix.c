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

#include <stdint.h>
#include <stdlib.h>

#include "stack.h"
#include <sys/mman.h>
#include <unistd.h>

#include "sanitizer_p.h"
#include "goconc/scheduler.h"

// Fallback for older systems
#if !defined(MAP_ANONYMOUS) && defined(MAP_ANON)
#  define MAP_ANONYMOUS MAP_ANON
#endif

static long page_size = -1;
static constexpr int GUARD_PAGE_COUNT = 1;
static constexpr size_t MAX_STACK_SIZE = 1073741824;
static constexpr size_t MAX_SLAB_COUNT = 1024; // 1024 stacks per slab
static size_t slab_count = 64;
static size_t default_usable;
/// Array of usable stack bases
static void** stack_pool;
/// The amount of entries in use
static size_t stack_pool_size;
/// The number of allocated slots
static size_t stack_pool_capacity;

/// Reserve extra memory for the stack pool
/// @param new_capacity The total number of stacks the pool needs to be able to hold
/// @return 0 on success, or if the size of the pool is already large enough, -1 on realloc failure
static int stack_pool_reserve(size_t new_capacity) {
    if (stack_pool_capacity >= new_capacity) return 0;
    // Get the current capacity and double it by two until it's large enough
    size_t capacity = stack_pool_capacity ? stack_pool_capacity : 1024;
    while (capacity < new_capacity) {
        capacity *= 2;
    }
    // Realloc the array
    void** temp = realloc(stack_pool, capacity * sizeof(void*));
    if (!temp) return -1;
    stack_pool = temp;
    stack_pool_capacity = capacity;
    return 0;
}

/// Push a stack back into the pool after use
/// @param stack_base The pointer to the address at the base of the stack
/// @return 0 on success, -1 on failure
static int stack_pool_push(void* stack_base) {
    if (stack_pool_reserve(stack_pool_size + 1) != 0) return -1;
    stack_pool[stack_pool_size] = stack_base;
    stack_pool_size++;
    return 0;
}

/// Pop a stack off the stack pool
/// @return The popped stack on success, nullptr on failure
static void* stack_pool_pop() {
    return stack_pool_size ? stack_pool[--stack_pool_size] : NULL;
}

int gc_stack_allocate_one(gc_stack *stack, size_t total, size_t guard_page_size, size_t rounded_size) {
    // mmap the pages
    void *mmap_result = mmap(NULL, total, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mmap_result == MAP_FAILED) {
        return -1;
    }
    // Protect the lowest page as a guard
    int mprotect_result = mprotect(mmap_result, guard_page_size, PROT_NONE);
    if (mprotect_result == -1) {
        munmap(mmap_result, total);
        return -1;
    }
    // Fill the struct with the data of the new allocation
    stack->alloc_base = mmap_result;
    stack->alloc_size = total;
    stack->stack_base = (void*)((uintptr_t)mmap_result + guard_page_size);
    stack->stack_size = rounded_size;
    stack->in_slab = false;

    return 0;
}

/**
 * Allocates a set amount of space for the gc_stack.
 *
 * @param stack The gc_stack to allocate.
 * @param usable_size The usable size of the gc_stack.
 * @return 0 on success, -1 if mmap or mprotect fails, or if the size of the allocation is invalid.
 */
int gc_stack_allocate(gc_stack *stack, size_t usable_size) {
    // Get the page size on the first allocation
    if (page_size == -1) {
        page_size = sysconf(_SC_PAGESIZE);
        if (page_size <= 0) {
            page_size = -1;
            return -1;
        }
        default_usable = (GC_DEFAULT_STACK_SIZE + page_size - 1) / page_size * page_size;
    }
    size_t page = (size_t)page_size;
    // Check for valid size
    if (usable_size < page || usable_size > MAX_STACK_SIZE) return -1;
    // Calculate the number of required pages, rounded up, and convert it back to size_t
    size_t rounded_size = (usable_size + page - 1) / page * page;
    // Add extra page(s) as a guard
    size_t guard_page_size = page * GUARD_PAGE_COUNT;
    size_t total = rounded_size + guard_page_size;
    // If the size is the default stack size, take one from the pool if there is one
    if (rounded_size == default_usable) {
        void* stack_base = stack_pool_pop();
        if (stack_base != NULL) {
            // Unpoison it first
            GC_ASAN_UNPOISON(stack_base, rounded_size);
            // Fill the struct with the data of the new allocation
            stack->stack_base = stack_base;
            stack->stack_size = rounded_size;
            stack->alloc_base = (char *)stack_base - guard_page_size;
            stack->alloc_size = total;
            stack->in_slab = true;
            return 0;
        }
        // If there isn't one, allocate a new slab
        size_t slab_bytes = total * slab_count;
        // Reserve space in the pool for the new stacks
        if (stack_pool_reserve(stack_pool_size + slab_count) == -1) {
            // Can't reserve enough space. Map a single stack outside the pool
            return gc_stack_allocate_one(stack, total, guard_page_size, rounded_size);
        }
        void* mmap_result = mmap(NULL, slab_bytes, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
        if (mmap_result != MAP_FAILED) {
            // Create a stack struct for every stack in the struct
            // The first stack is given to the struct that we're currently trying to allocate for
            void* slot = mmap_result;
            if (mprotect(slot, guard_page_size, PROT_NONE) == -1) {
                munmap(slot, slab_bytes);
                return -1;
            }
            // Fill the stack struct
            stack->alloc_base = slot;
            stack->alloc_size = total;
            stack->stack_base = slot + guard_page_size;
            stack->stack_size = rounded_size;
            stack->in_slab = true;
            // The rest are added to the pool
            for (size_t i = 1; i < slab_count; i++) {
                char* pool_slot = (char*)mmap_result + i*total;
                if (mprotect(pool_slot, guard_page_size, PROT_NONE) == -1) {
                    // If we fail to mprotect a stack, unmap the rest of them
                    munmap(pool_slot, total * (slab_count - i));
                    break;
                }

                void* usable_slot = pool_slot + guard_page_size;
                stack_pool_push(usable_slot);
                GC_ASAN_POISON(usable_slot, rounded_size);
            }
            // Grow the slab size
            slab_count = (slab_count * 2) <= MAX_SLAB_COUNT ? (slab_count * 2) : MAX_SLAB_COUNT;
            return 0;
        }
        // mmap failed, fall through to retry mapping just one stack
    }
    // Otherwise, map a single stack
    return gc_stack_allocate_one(stack, total, guard_page_size, rounded_size);
}

/// Free a stack
/// @details Unmaps a stack if it's of a non-standard size, or if the pool is full.
/// Otherwise, zeroes the stack and places it back into the pool at the head.
/// @param stack The stack to free
void gc_stack_free(gc_stack *stack) {
    // If the stack is of default size, put it back in the pool if it's part of a slab
    if (stack->stack_size == default_usable && stack->in_slab) {
        if (stack_pool_push(stack->stack_base) == -1) {
            // This shouldn't happen unless we ran out of memory.
            abort();
        }
        GC_ASAN_POISON(stack->stack_base, stack->stack_size);
        *stack = (gc_stack){0};
        return;
    }
    // Otherwise, unmap it
    GC_ASAN_UNPOISON(stack->stack_base, stack->stack_size);
    munmap(stack->alloc_base, stack->alloc_size);
    *stack = (gc_stack){0};
}