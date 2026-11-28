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
#include <dirent.h>

#include "goconc.h"
// Test that the gc_net_dial_context implementation works as intended

int count_fds() {
    int fd_count = 0;
    char buffer[1024];
    struct dirent* entry;

    snprintf(buffer, 1024, "/proc/%d/fd", getpid());
    DIR* dir = opendir(buffer);
    while ((entry = readdir(dir)) != nullptr) {
        fd_count++;
    }
    closedir(dir);
    return fd_count;
}

void canceller(void* args) {
    gc_context* ctx = args;
    gc_sleep(100 * GC_MILLISECOND);
    gc_context_cancel(ctx);
}

void test(void* args) {
    // Count up the open file descriptors to make sure nothing leaked
    int start = count_fds();
    fprintf(stderr, "FD COUNT: %d\n", start);
    // Create a listener with a backlog of 0
    gc_fd* listener = gc_net_listen("127.0.0.1", 3838, 0);
    // Fill up the backlog (0 + 1 = 1)
    gc_fd* ignored = gc_net_dial("127.0.0.1", 3838);
    // Test timing out a connection using a context with timeout
    gc_context* timeout = gc_context_with_timeout(gc_background_context(), 100 * GC_MILLISECOND);
    gc_fd* test_1 = gc_net_dial_context(timeout, "127.0.0.1", 3838);
    int err = errno;
    assert(test_1 == nullptr);
    if (err == 0) {
        fprintf(stderr, "No errno in test 1.");
        abort();
    }
    // Check that the error is "Deadline Exceeded"
    fprintf(stderr, "Test 1: %s\n", strerror(err));
    assert(err == ETIME);
    // Test cancelling a connection using a context with cancel
    gc_context* cancel = gc_context_with_cancel(gc_background_context());
    gc_go(canceller, cancel);
    gc_fd* test_2 = gc_net_dial_context(cancel, "127.0.0.1", 3838);
    err = errno;
    assert(test_2 == nullptr);
    if (err == 0) {
        fprintf(stderr, "No errno in test 2.");
        abort();
    }
    // Check that the error is "Operation Canceled"
    fprintf(stderr, "Test 2: %s\n", strerror(err));
    assert(err == ECANCELED);
    // Test dialing with an already cancelled context
    gc_fd* test_3_1 = gc_net_dial_context(cancel, "127.0.0.1", 3838);
    err = errno;
    assert(test_3_1 == nullptr);
    if (err == 0) {
        fprintf(stderr, "No errno in test 3.1.");
        abort();
    }
    fprintf(stderr, "Test 3.1: %s\n", strerror(err));
    assert(err == ECANCELED);

    gc_fd* test_3_2 = gc_net_dial_context(timeout, "127.0.0.1", 3838);
    err = errno;
    assert(test_3_2 == nullptr);
    if (err == 0) {
        fprintf(stderr, "No errno in test 3.2.");
        abort();
    }
    fprintf(stderr, "Test 3.2: %s\n", strerror(err));
    assert(err == ETIME);
    // Close the listener and the ignored dial
    gc_fd_close(ignored);
    gc_fd_close(listener);
    // Count up the open file descriptors to make sure nothing leaked
    int end = count_fds();
    fprintf(stderr, "FD COUNT: %d\n", end);
    assert(end - start == 1); // One fd remains "leaked", that is the epoll fd
    // Cleanup
    gc_context_free(timeout);
    gc_context_free(cancel);
}

int main() {
    gc_go(test, nullptr);
    gc_run();

    return 0;
}