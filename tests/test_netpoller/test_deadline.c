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
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "goconc.h"
// Test that the gc_fd deadline implementation works as intended

void helper(void* arg) {
    gc_fd* read_fd = arg;
    char buff;
    gc_mono_time now = gc_monotonic_time_now();
    if (gc_fd_read(read_fd, &buff, 1) == -1) {
        if (errno == ETIMEDOUT) {
            fprintf(stderr, "Timed out after %ld s.\n", (gc_monotonic_time_now() - now) / GC_SECOND);
        }
        else {
            fprintf(stderr, "1. Got a different error: %s\n", strerror(errno));
            abort();
        }
        assert(errno == ETIMEDOUT);
    }
    else {
        fprintf(stderr, "1. Read data successfully somehow.\n");
        abort();
    }
}

typedef struct test_args {
    gc_fd* read_fd;
    gc_fd* write_fd;
} test_args;
void test(void* arg) {
    test_args* args = arg;
    // Add a 1s Read deadline
    gc_mono_time deadline = gc_monotonic_time_add(gc_monotonic_time_now(), 1 * GC_SECOND);
    gc_fd_set_read_deadline(args->read_fd, deadline);
    // Read from the pipe. We should wake after ~1s with ETIMEDOUT
    char buff;
    if (gc_fd_read(args->read_fd, &buff, 1) == -1) {
        if (errno == ETIMEDOUT) {
            fprintf(stderr, "1. Timed out.\n");
        }
        else {
            fprintf(stderr, "1. Got a different error: %s\n", strerror(errno));
            abort();
        }
        assert(errno == ETIMEDOUT);
    }
    else {
        fprintf(stderr, "1. Read data successfully somehow.\n");
        abort();
    }
    // Read from the pipe with the expired Read deadline
    if (gc_fd_read(args->read_fd, &buff, 1) == -1) {
        if (errno == ETIMEDOUT) {
            fprintf(stderr, "2. Timed out.\n");
        }
        else {
            fprintf(stderr, "2. Got a different error: %s\n", strerror(errno));
            abort();
        }
        assert(errno == ETIMEDOUT);
    }
    else {
        fprintf(stderr, "2. Read data successfully somehow.\n");
        abort();
    }
    // Reset a deadline to be shorter, then longer
    // Shorter
    gc_fd_set_read_deadline(args->read_fd, gc_monotonic_time_add(gc_monotonic_time_now(), 10 * GC_SECOND));
    gc_go(helper, args->read_fd);
    gc_fd_set_read_deadline(args->read_fd, gc_monotonic_time_add(gc_monotonic_time_now(), 5 * GC_SECOND));
    gc_sleep(6 * GC_SECOND);
    // Longer
    gc_fd_set_read_deadline(args->read_fd, gc_monotonic_time_add(gc_monotonic_time_now(), 3 * GC_SECOND));
    gc_go(helper, args->read_fd);
    gc_fd_set_read_deadline(args->read_fd, gc_monotonic_time_add(gc_monotonic_time_now(), 6 * GC_SECOND));
    gc_sleep(7 * GC_SECOND);
    // Check that the deadlines are separate
    gc_fd_set_read_deadline(args->read_fd, gc_monotonic_time_add(gc_monotonic_time_now(), 3 * GC_SECOND));
    gc_fd_set_write_deadline(args->write_fd, gc_monotonic_time_add(gc_monotonic_time_now(), 8 * GC_SECOND));
    gc_go(helper, args->read_fd);
    
    gc_sleep(4 * GC_SECOND);
    // Write after the read deadline passes, but before the write deadline
    if (gc_fd_write(args->write_fd, &buff, 1) != -1) {
        fprintf(stderr, "3.1. Sent data successfully.\n");
    }
    else {
        fprintf(stderr, "3.1. Could not send data: %s\n", strerror(errno));
        abort();
    }
    gc_sleep(4 * GC_SECOND);
    // Write after the write deadline passes
    if (gc_fd_write(args->write_fd, &buff, 1) != -1) {
        fprintf(stderr, "3.2. Sent data successfully somehow.\n");
        abort();
    }
    if (errno == ETIMEDOUT) {
        fprintf(stderr, "3.2. Timed out.\n");
    }
    else {
        fprintf(stderr, "3.2. Got a different error: %s\n", strerror(errno));
        abort();
    }
    assert(errno == ETIMEDOUT);
    gc_fd_close(args->read_fd);
    gc_fd_close(args->write_fd);
}

int main() {
    // Create the pipe
    int pipefd[2];
    pipe(pipefd);
    // Wrap both ends
    gc_fd* read_fd = gc_fd_wrap(pipefd[0]);
    gc_fd* write_fd = gc_fd_wrap(pipefd[1]);

    test_args args = { read_fd, write_fd };
    gc_go(test, &args);
    gc_run();

    return 0;
}
