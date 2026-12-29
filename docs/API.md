# GoConC API
This is the documentation for GoConC, a Modern C library for Go-style concurrency.
## Table of Contents
- [Goroutines And The Scheduler](#goroutines-and-the-scheduler)
- [The Main Goroutine](#the-main-goroutine)
- [Semaphore](#semaphore)
- [Channel](#channel)
- [Mutex](#mutex)
- [RWMutex](#rwmutex)
- [WaitGroup](#waitgroup)
- [Cond](#cond)
- [Once](#once)
- [Select](#select)
- [DateTime](#datetime)
- [Timers](#timers)
- [Context](#context)
- [Netpoller](#netpoller)
- [Macros](#macros)

## Goroutines And The Scheduler
Goroutines are created out of functions with the following signature:
```C
void function_name(void* arg)
```

### Start the scheduler loop.
#### gc_run()
```C
void gc_run()
```
Runs the scheduler loop until the run queue is emptied.
If the run queue is empty while the goroutine count is above 0, the scheduler considers it a deadlock
and will abort execution of the program.
```C
void print(void* args) {
    printf("I am a goroutine\n");
}

int main() {
    gc_go(print, nullptr);
    gc_go(print, nullptr);
    gc_run();

    return 0;
}
```
### Start a new goroutine
#### gc_go()
```C
int gc_go(entry_function function, void *arg)
```
Starts a new goroutine with GC_DEFAULT_STACK_SIZE (64 KB) of stack size.
#### Parameters
 - **function** - the function that runs inside the goroutine
 - **arg** - the argument for said function
#### Returns
 - **GC_SUCCESS** on success
 - **GC_GOROUTINE_ALLOC_ERROR** if the goroutine could not be allocated
 - **GC_STACK_ALLOC_ERROR** if the stack could not be allocated
<hr>

#### gc_go_sized()
```C
int gc_go_sized(entry_function function, void *arg, size_t size)
```
Starts a new goroutine with the specified stack size.
#### Parameters
 - **function** - the function that runs inside the goroutine
 - **arg** - the argument for said function
 - **size** - the stack size to allocate
#### Returns
 - **GC_SUCCESS** on success
 - **GC_GOROUTINE_ALLOC_ERROR** if the goroutine could not be allocated
 - **GC_STACK_ALLOC_ERROR** if the stack could not be allocated
<hr>

#### gc_Gosched()
```C
void gc_Gosched()
```
Pauses the currently running goroutine and yields control to the scheduler.
```C
void print_A(void* args) {
    printf("A0 ");
    gc_Gosched();
    printf("A1 ");
    gc_Gosched();
    printf("A2 ");
}

void print_B(void* args) {
    printf("B0 ");
    gc_Gosched();
    printf("B1 ");
    gc_Gosched();
    printf("B2 ");
}

int main() {
    gc_go(print_A, nullptr);
    gc_go(print_B, nullptr);
    
    gc_run();

    return 0;
}
```
Output: `A0 B0 A1 B1 A2 B2 `
## The Main Goroutine
In Go, the main function runs on its own goroutine. This is what allows you to do things such as e.g. yield control to the scheduler, or get blocked by channel operations or a mutex, without the rest of the goroutines being blocked along with it. In GoConC, this can be achieved in one of two ways.
### Custom Main Goroutine Using gc_main()
You can create your own main goroutine by calling `gc_main()`
```C
int gc_main(int (*func)(void *), void *arg)
```
#### Parameters
 - **func** - The function to run, has to have the following signature:
    ```C
    int name(void* arg)
    ```
 - **arg** - The function's argument
#### Returns
 - The return value of the function (the exit code)

`gc_main()` will pass the argument to the function, as well as start the scheduler loop.
### gc_user_main() And The GoConC::main Sublibrary
Alternatively, you can link the GoConC::main sublibrary and define the `int gc_user_main()` function as your main goroutine. The sublibrary provides its own `main()` function that makes `gc_user_main()` the main goroutine using `gc_main()`, passes it command line arguments (if needed), and starts the scheduler loop.

## Semaphore
### GC_SEMAPHORE_INIT()
```C
#define GC_SEMAPHORE_INIT(n) { ._size = (n) }
```
A macro that creates a weighted semaphore with the max weight of `n`. Useful for static/global semaphores.
#### Parameters
 - **n** - The number of permits the semaphore will hold
<hr/>

### gc_semaphore_init()
```C
void gc_semaphore_init(gc_semaphore* sem, int n)
```
Initializes a semaphore with the specified number of permits. Use it once after declaring the local variable. For a global variable use the [GC_SEMAPHORE_INIT()](#gc_semaphore_init) macro instead.
#### Parameters
 - **sem** - The semaphore to initialize
 - **n** - The number of permits the semaphore will hold
<hr/>

### gc_semaphore_acquire()
```C
void gc_semaphore_acquire(gc_semaphore* semaphore, int n)
```
Acquires the specified non-negative number of permits from the semaphore, blocking if necessary.
#### Parameters
 - **semaphore** - The semaphore to acquire from
 - **n** - The amount of permits to acquire
<hr/>

### gc_semaphore_release()
```C
void gc_semaphore_release(gc_semaphore* semaphore, int n)
```
Releases the specified non-negative number of permits to the semaphore.
#### Parameters
 - **semaphore** - The semaphore to release to
 - **n** - The amount of permits to release
<hr/>

### gc_semaphore_try_acquire()
```C
bool gc_semaphore_try_acquire(gc_semaphore* semaphore, int n)
```
Tries to acquire the specified non-negative number of permits from the semaphore without blocking. Failure leaves the semaphore unchanged.
#### Parameters
 - **semaphore** - The semaphore to acquire from
 - **n** - The amount of permits to acquire
#### Returns
 - `true` on success
 - `false` if the acquire operation would block
<br><br>

## Channel
### gc_make()
```C
gc_channel* gc_make(size_t unit_size, int buffer_size)
```
Creates a new channel and allocates memory for it and its buffer (if applicable).
> [!WARNING]
> You must call [gc_free()](#gc_free) after you finish using the channel (or at the end of the program) to free the memory allocated to the channel, otherwise you'll get a memory leak.
#### Parameters
 - **unit_size** - The size of one unit of data, e.g. <code>sizeof(int)</code>
 - **buffer_size** - The size of the buffer of a buffered channel. Use <code>0</code> for an unbuffered channel
#### Returns
 - The created `gc_channel` on success
 - `nullptr` on allocation failure
```C
gc_channel* channel = gc_make(sizeof(int), 0);  
```
<hr/>

### gc_free()
```C
void gc_free(gc_channel* chan)
```
Frees memory allocated to a channel and its buffer (if applicable).
> [!WARNING]
> Must be called after you finish using the channel (or at the end of the program) to free the memory allocated to the channel, otherwise you'll get a memory leak.
#### Parameters
 - **chan** - The channel to free
<hr/>

### gc_send()
```C
int gc_send(gc_channel *chan, void *data)
```
Sends data into the channel
Uses direct handoff when possible instead of storing the data in the buffer. Unbuffered channels only use direct handoff.
#### Parameters
 - **chan** - The channel to send data into
 - **data** - The data to send into the channel
#### Returns
 - **GC_CHANNEL_OK** on success
 - **GC_CHANNEL_CLOSED** if the channel was closed
```C
gc_channel* channel = gc_make(sizeof(int), 10);
...
int data = 278;
gc_send(channel, &data); 
```
<hr/>

### gc_receive()
```C
int gc_receive(gc_channel *chan, void *data)
```
Receives data from the channel.
#### Parameters
 - **chan** - The channel to receive data from
 - **data** - The pointer to where to place the data
#### Returns
 - **GC_CHANNEL_OK** on success
 - **GC_CHANNEL_CLOSED** if the channel was closed
```C
int received_value;
if (gc_receive(channel, &received_value) == GC_CHANNEL_OK) {
    printf("Receiver has received a value %d\n", received_value);
}
```
<hr/>

### gc_close()
```C
int gc_close(gc_channel *chan)
```
Closes the channel.
#### Parameters
 - **chan** - The pointer to the channel to close
#### Returns
 - **GC_CHANNEL_OK** on success
<hr/>

### gc_try_receive()
```C
int gc_try_receive(gc_channel *chan, void *data)
```
Receive data from the channel without blocking.
#### Parameters
 - **chan** - The channel to receive data from
 - **data** - The pointer to where to place the data
#### Returns
 - **GC_CHANNEL_OK** on success
 - **GC_CHANNEL_CLOSED** if the channel was closed
 - **GC_CHANNEL_WOULD_BLOCK** if the receive operation would block
<hr/>

### gc_try_send()
```C
int gc_try_send(gc_channel *chan, void *data)
```
Send data into the channel without blocking.
#### Parameters
 - **chan** - The channel to send data into
 - **data** - The data to send into the channel
#### Returns
 - **GC_CHANNEL_OK** on success
 - **GC_CHANNEL_CLOSED** if the channel was closed
 - **GC_CHANNEL_WOULD_BLOCK** if the send operation would block
<br><br>

## Mutex
> [!WARNING]
> Do NOT copy/pass by value, it will corrupt the wait queue.
### GC_MUTEX_INIT
```C
#define GC_MUTEX_INIT {{0}}
```
Initializer for readability. A new mutex must be initialized to a zeroed state before use.
<hr/>

### gc_mutex_lock()
```C
void gc_mutex_lock(gc_mutex* mu)
```
Tries to lock the Mutex. If it is already locked, the goroutine is blocked until it becomes available.
#### Parameters
 - **mu** - The Mutex to lock
<hr/>

### gc_mutex_unlock()
```C
void gc_mutex_unlock(gc_mutex* mu)
```
Unlocks a locked Mutex. Aborts if the Mutex is already unlocked.
> [!NOTE]
> A locked Mutex can be unlocked by a different goroutine than the one that locked it.
#### Parameters
 - **mu** - The Mutex to unlock
<hr/>

### gc_mutex_trylock()
```C
bool gc_mutex_trylock(gc_mutex* mu)
```
Try to lock a Mutex Lock and report the result
> [!NOTE]
> There are very few cases when one would legitimately need to use this.
#### Parameters
 - **mu** - The Mutex to try locking
#### Returns
 - `true` on success
 - `false` if it would be blocked
<br><br>

## RWMutex
Reader-Writer Mutex lock. Allows multiple readers or one writer at a time. Works off of a service queue to ensure fairness between readers and writers.
> [!WARNING]
> Do NOT copy/pass by value, it will corrupt the wait queue.
### GC_RWMUTEX_INIT
```C
#define GC_RWMUTEX_INIT {{0}}
```
Initializer for readability. A new RWMutex must be initialized to a zeroed state before use.
<hr/>

### gc_rwmutex_Rlock()
```C
void gc_rw_mutex_Rlock(gc_rw_mutex* rwlock)
```
Acquires a read lock on the RWMutex.
#### Parameters
 - **rwlock** - The RWMutex to lock for reading
<hr/>

### gc_rw_mutex_Runlock()
```C
void gc_rw_mutex_Runlock(gc_rw_mutex* rwlock)
```
Unlocks one reader lock on `rwlock`. Does not affect any other reader locks.
#### Parameters
 - **rwlock** - The RWMutex to undo the lock on
<hr/>

### gc_rw_mutex_tryRlock()
```C
bool gc_rw_mutex_tryRlock(gc_rw_mutex* rwlock)
```
Tries to lock `rwlock` for reading and reports the result, without blocking.
> [!NOTE]
> There are very few cases when one would legitimately need to use this.
#### Parameters
 - **rwlock** - The RWMutex to try locking
#### Returns
 - `true` on success
 - `false` if it would be blocked
<hr/>

### gc_rw_mutex_lock()
```C
void gc_rw_mutex_lock(gc_rw_mutex* rwlock)
```
Acquires a write lock on the RWMutex. If the lock is already locked for any operation, it blocks until the lock is completely free.
#### Parameters
 - **rwlock** - The RWMutex to lock for writing
<hr/>

### gc_rw_mutex_unlock()
```C
void gc_rw_mutex_unlock(gc_rw_mutex* rwlock)
```
Unlocks a write lock on the RWMutex. Aborts if the RWMutex is already unlocked.
#### Parameters
 - **rwlock** - The RWMutex to unlock
<hr/>

### gc_rw_mutex_trylock()
```C
bool gc_rw_mutex_trylock(gc_rw_mutex* rwlock)
```
Tries to lock `rwlock` for writing and reports the result, without blocking.
> [!NOTE]
> There are very few cases when one would legitimately need to use this.
#### Parameters
 - **rwlock** - The RWMutex to try locking
#### Returns
 - `true` on success
 - `false` if it would be blocked
<br><br>

## WaitGroup
### gc_wg_make()
```C
gc_waitgroup* gc_wg_make()
```
Creates a new WaitGroup and initializes its queue.
> [!WARNING]
> You must call [gc_wg_free](#gc_wg_free) after you finish using the WaitGroup
> (or at the end of the program) to free the memory allocated to it, otherwise you'll get a memory leak.
#### Returns
- The pointer to the created gc_waitgroup on success
- `nullptr` on allocation failure
<hr/>

### gc_wg_free()
```C
void gc_wg_free(gc_waitgroup* wg)
```
Frees memory allocated to a WaitGroup.
> [!WARNING]
> Must be called after you finish using the WaitGroup (or at the end of the program)
> to free the memory allocated to it, otherwise you'll get a memory leak.
#### Parameters
 - **wg** - The WaitGroup to free
<hr/>

### gc_wg_add()
```C
void gc_wg_add(gc_waitgroup* wg, long delta)
```
Add the delta to the WaitGroup's counter.
> [!NOTE]
> If the counter becomes zero, all goroutines blocked by [gc_wg_wait](#gc_wg_wait) are unblocked.
> If the counter goes negative, the program aborts.
#### Parameters
 - **wg** - The target WaitGroup
 - **delta** - The value to add to the WaitGroup's counter
<hr/>

### gc_wg_done()
```C
void gc_wg_done(gc_waitgroup* wg)
```
Decrement the WaitGroup's counter by 1. Equivalent to calling <code>gc_wg_add(wg, -1)</code>
#### Parameters
 - **wg** - The target WaitGroup
<hr/>

### gc_wg_wait()
```C
void gc_wg_wait(gc_waitgroup* wg)
```
Wait until the WaitGroup's task counter is zero.
Parks the goroutine until the counter reaches zero.
#### Parameters
 - **wg** - The target WaitGroup
<br><br>

## Cond
A condition variable for synchronization. Works as a rendezvous point for goroutines waiting for or announcing the occurrence of an event.

For many simple cases a channel will be much easier to use, with a send corresponding to a signal and a close corresponding to a broadcast.

Unlike Go, the struct does not hold a reference to the Mutex/RWMutex lock. Instead, it is passed into the specific wait function and unlocked/relocked by it. You may create a custom wrapper struct to hold both at once for easier usage.

### GC_COND_INIT
```C
#define GC_COND_INIT {{0}}
```
Initializer for readability. A new `Cond` must be initialized to a zeroed state before use.
<hr/>

### gc_cond_wait_mutex()
```C
void gc_cond_wait_mutex(gc_cond* cond, gc_mutex* mutex)
```
Waits for a signal on the condition variable, releasing the mutex before blocking.
Once it is woken up by a signal/broadcast, it relocks the lock again.
#### Parameters
 - **cond** - The condition variable to wait on
 - **mutex** - The mutex lock to use for waiting
<hr/>

### gc_cond_wait_rw_mutex()
```C
void gc_cond_wait_rw_mutex(gc_cond* cond, gc_rw_mutex* rwlock)
```
Waits for a signal on the condition variable, releasing the read-write mutex as a Writer before blocking.
Once it is woken up by a signal/broadcast, it relocks the lock again.
#### Parameters
 - **cond** - The condition variable to wait on
 - **rwlock** - The RWMutex lock to use for waiting, locked as a writer
<hr/>

### gc_cond_wait_rw_mutex_Rlock()
```C
void gc_cond_wait_rw_mutex_Rlock(gc_cond* cond, gc_rw_mutex* rwlock)
```
Waits for a signal on the condition variable, releasing the read-write mutex as a Reader before blocking.
Once it is woken up by a signal/broadcast, it relocks the lock again.
#### Parameters
 - **cond** - The condition variable to wait on
 - **rwlock** - The RWMutex lock to use for waiting, locked as a reader
<hr/>

### gc_cond_signal()
```C
void gc_cond_signal(gc_cond* cond)
```
Wakes up one goroutine waiting on the condition variable, if there is any. The caller is not required to hold the lock before signaling.
#### Parameters
 - **cond** - The condition variable to signal on
<hr/>

### gc_cond_broadcast()
```C
void gc_cond_broadcast(gc_cond* cond)
```
Wakes up all goroutines waiting on the condition variable. The caller is not required to hold the lock before broadcasting.
#### Parameters
 - **cond** - The condition variable to broadcast on
<br><br>

## Once
Makes sure that the given function only ever runs once
> [!WARNING]
> Do NOT copy/pass by value, it will corrupt the wait queue.

### gc_once_do()
```C
void gc_once_do(gc_once* once, entry_function func, void *arg)
```
Calls `func` if and only if [gc_once_do](#gc_once_do) is being called for the first time with the given instance of `once`. All other calls made with the
same instance will return without calling their `func`.
> [!WARNING]
> If `func` calls [gc_once_do](#gc_once_do), you will get a deadlock.
#### Parameters
 - **once** - The pointer to the shared Once
 - **func** - The function to run only once
 - **arg** - The argument for the function
<br><br>

## Select
### gc_select_case
```C
typedef struct gc_select_case {
    gc_channel *channel;
    GC_CASE_DIRECTION direction;
    void* data;
    bool closed;
} gc_select_case;
```
A case of a select statement.
This struct represents an individual case of a select. One or more of these can be placed in an array and provided to [gc_select](#gc_select) to be considered part of one select statement.
#### Fields
   - **channel** - The channel to send/receive data from
   - **direction** - The direction of the operation, either `GC_CASE_SEND` or `GC_CASE_RECEIVE`
   - **data** - The data to send or the pointer to where to place the received data
   - **closed** - Whether the case was chosen because its channel got closed. Set to `false` by default
<hr/>

### gc_select()
```C
int gc_select(gc_select_case* case_list, size_t num_cases, bool has_default)
```
Wait on multiple channels.
Lets a goroutine wait on multiple communication operations.
Blocks until one of its cases can run, then it executes that case.
Checks cases in random order for fairness.
> [!WARNING]
> The maximum number of cases in a select is capped at 64
#### Parameters
 - **case_list** - The array of [gc_select_case](#gc_select_case) cases
 - **num_cases** - The amount of cases in the list
 - **has_default** - Whether the select operates as if it has a default case, i.e. does not block if no case can run
#### Returns
 - The index of the winning case, `-1` if no case is available and `has_default == true`
<br><br>

## DateTime
A header for working with date and time. Provides a `gc_time` struct that can be used to represent a point in time, duration and timestamp types, as well as macro constants for time units. It also provides functions for working with time.

### gc_duration
```C
typedef int64_t gc_duration;
```
Time in nanoseconds between two points.

### gc_mono_time
```C
typedef int64_t gc_mono_time;
```
Monotonic time in nanoseconds.

### gc_wall_time
```C
typedef int64_t gc_wall_time;
```
Wall clock time in nanoseconds since Unix epoch.
<hr>

### Common Time Duration Constants
Similar to Go, divide/multiply by the constant to count/convert the number of units.
#### GC_NANOSECOND
```C
#define GC_NANOSECOND ((gc_duration)1)
```

#### GC_MICROSECOND
```C
#define GC_MICROSECOND (GC_NANOSECOND * 1000)
```

#### GC_MILLISECOND
```C
#define GC_MILLISECOND (GC_MICROSECOND * 1000)
```

#### GC_SECOND
```C
#define GC_SECOND (GC_MILLISECOND * 1000)
```

#### GC_MINUTE
```C
#define GC_MINUTE (GC_SECOND * 60)
```

#### GC_HOUR
```C
#define GC_HOUR (GC_MINUTE * 60)
```
<hr>

### gc_datetime Struct
```C
typedef struct gc_datetime {
    int year;
    int month;
    int day;
    int hours;
    int minutes;
    int seconds;
    int32_t nanoseconds;
    int weekday;
    long utc_offset;
} gc_datetime;
```
<hr>

### gc_monotonic_time_now()
```C
gc_mono_time gc_monotonic_time_now()
```
Gets the current monotonic timestamp.
#### Returns
 - The current monotonic timestamp in nanoseconds
<hr>

### gc_wall_clock_time_now()
```C
gc_wall_time gc_wall_clock_time_now()
```
Gets the current wall clock timestamp.
#### Returns
 - The current wall clock timestamp in nanoseconds since Unix epoch
<hr>

### gc_monotonic_time_add()
```C
gc_mono_time gc_monotonic_time_add(gc_mono_time time, gc_duration duration)
```
Type-safe addition of a duration to a monotonic timestamp. Clamps the result to prevent overflow/underflow.
#### Parameters
 - **time** - The monotonic timestamp
 - **duration** - The duration to add to the timestamp
#### Returns
 - The resulting monotonic timestamp
<hr>

### gc_wall_time_add()
```C
gc_wall_time gc_wall_time_add(gc_wall_time time, gc_duration duration)
```
Type-safe addition of a duration to a wall clock timestamp. Clamps the result to prevent overflow/underflow.
#### Parameters
 - **time** - The wall clock timestamp
 - **duration** - The duration to add to the timestamp
#### Returns
 - The resulting wall clock timestamp
<hr>

### gc_wall_unix()
```C
int64_t gc_wall_unix(gc_wall_time time)
```
Gets the amount of seconds since unix epoch of a wall clock timestamp.
#### Parameters
 - **time** - The wall clock timestamp
#### Returns
- Whole seconds since unix epoch for the given timestamp
<hr>

### gc_wall_ns()
```C
int32_t gc_wall_ns(gc_wall_time time)
```
Gets the amount of nanoseconds since unix epoch of a wall clock timestamp.
#### Parameters
 - **time** - The wall clock timestamp
#### Returns
 - Nanoseconds since unix epoch for the given timestamp
<hr>

### gc_wall_to_datetime()
```C
gc_datetime gc_wall_to_datetime(gc_wall_time time, bool utc)
```
Convert a wall clock timestamp into a [`gc_datetime`](#gc_datetime-struct) struct.
#### Parameters
 - **time** - The wall clock timestamp
 - **utc** - Whether to convert the timestamp to UTC or local time
#### Returns
 - The filled [`gc_datetime`](#gc_datetime-struct) struct representing the given timestamp
<hr>

### gc_wall_format()
```C
size_t gc_wall_format(gc_wall_time time, char* buffer, size_t size, char* format, bool utc, bool ns)
```
Formats a wall clock timestamp into a string representation given a format string, e.g. `%Y-%m-%d %H:%M:%S`.
#### Parameters
 - **time** - The wall clock timestamp to format
 - **buffer** - The character buffer to write the result into
 - **size** - The size of the buffer
 - **format** - The format string, e.g. `%Y-%m-%d %H:%M:%S`
 - **utc** - Whether to format the timestamp as UTC or local time
 - **ns** - Whether to include nanoseconds in the formatted string
#### Returns
 - If the formatted string fits in the provided buffer, the number of bytes written. Otherwise, `0`.
<br><br>

## Timers
### gc_sleep()
```C
void gc_sleep(gc_duration duration)
```
Pauses the current goroutine for at least the specified duration. A negative/zero duration will simply yield to the scheduler without waiting.
#### Parameters
 - **duration** - The amount of time the goroutine should sleep for.
<hr>

### gc_timer_make()
```C
gc_timer* gc_timer_make(gc_duration duration)
```
Creates a new timer and allocates memory for it. To get access to the channel that the timer sends to when it expires, use [gc_timer_get_channel()](#gc_timer_get_channel).
> [!WARNING]
> You must call [gc_timer_free()](#gc_timer_free) after you finish using the timer (or at the end of the program) to free the memory allocated to the timer, otherwise you'll get a memory leak.
>
> Do not manually free or close the timer's channel. It will be freed by [gc_timer_free()](#gc_timer_free).
#### Parameters
 - **duration** - The amount of time the timer should wait before sending into its channel.
#### Returns
 - The pointer to the created `gc_timer` on success, `nullptr` on allocation failure.
<hr>

### gc_timer_free()
```C
void gc_timer_free(gc_timer* timer)
```
Frees memory allocated to a timer and its channel.
> [!WARNING]
> Must be called after you finish using the timer (or at the end of the program) to free the memory allocated to it, otherwise you'll get a memory leak.
#### Parameters
 - **timer** - The timer to free
<hr>

### gc_timer_stop()
```C
bool gc_timer_stop(gc_timer* timer)
```
Stops the timer, preventing it from firing. Does not close the timer's channel, but prevents it from sending into it. The stopped timer can then be reused by calling [gc_timer_reset()](#gc_timer_reset).
#### Parameters
 - **timer** - The timer to stop
#### Returns
 - `true` if the timer was stopped before it fired
 - `false` if the timer had already expired or been stopped
<hr>

### gc_timer_reset()
```C
int gc_timer_reset(gc_timer* timer, gc_duration duration)
```
Resets the timer to expire after the specified duration.
#### Parameters
 - **timer** - The timer to reset
 - **duration** - The new duration for the timer.
#### Returns
 - **GC_ACTIVE_TIMER_RESET** if the timer was reset while it was still active.
 - **GC_INACTIVE_TIMER_RESET** if the timer had already expired or was stopped.
 - **GC_TIMER_HEAP_ALLOC_ERROR** if the timer heap could not reserve memory for the timer (in that case, the timer remains unchanged).
<hr>

### gc_timer_get_channel()
```C
gc_channel* gc_timer_get_channel(gc_timer* timer)
```
Gets the timer's internal channel that it sends to when it expires. Used when you wish to wait before executing a piece of code. When the timer expires, it will send the current time into this channel.
#### Parameters
 - **timer** - The timer to get the channel from
#### Returns
 - The pointer to the timer's channel
<hr>

### gc_ticker_make()
```C
gc_timer* gc_ticker_make(gc_duration period)
```
Creates a new ticker and allocates memory for it. The ticker sends to its channel after each tick.
To get access to the channel that the ticker sends to when it fires, use [gc_timer_get_channel()](#gc_timer_get_channel).
> [!WARNING]
> You must call [gc_ticker_free()](#gc_ticker_free) after you finish using the ticker (or at the end of the program) to free the memory allocated to the ticker, otherwise you'll get a memory leak.
>
> Do not manually free or close the ticker's channel. It will be freed by [gc_ticker_free()](#gc_ticker_free).
#### Parameters
 - **period** - The duration of the tick, i.e. the amount of time between each send.
#### Returns
 - The pointer to the created `gc_timer` ticker on success, `nullptr` on allocation failure.
<hr>

### gc_ticker_free()
```C
void gc_ticker_free(gc_timer* ticker)
```
Frees memory allocated to a ticker and its channel.
> [!WARNING]
> Must be called after you finish using the ticker (or at the end of the program) to free the memory allocated to it, otherwise you'll get a memory leak.
#### Parameters
 - **ticker** - The ticker to free
<hr>

### gc_ticker_stop()
```C
bool gc_ticker_stop(gc_timer* ticker)
```
Stops the ticker, preventing it from firing. No more ticks will be sent after the ticker is stopped.
#### Parameters
 - **ticker** - The ticker to stop
#### Returns
 - `true` if the ticker was stopped successfully, `false` if the ticker is already stopped.
<hr>

### gc_ticker_reset()
```C
int gc_ticker_reset(gc_timer* ticker, gc_duration period)
```
Resets the ticker, setting its tick period to the provided one.
#### Parameters
 - **ticker** - The ticker to reset
 - **period** - The new duration of the tick.
#### Returns
 - **GC_ACTIVE_TICKER_RESET** if the ticker was reset while it was still active.
 - **GC_INACTIVE_TICKER_RESET** if the ticker had already expired or was stopped.
 - **GC_TIMER_HEAP_ALLOC_ERROR** if the timer heap could not reserve memory for the ticker (in that case, the ticker remains unchanged).

### gc_ticker_close()
```C
int gc_ticker_close(gc_timer* ticker)
```
Closes a ticker by closing its channel. Used to notify goroutines that wait on the ticker's channel in a loop to stop waiting. Required if you will be freeing the ticker afterwards.
#### Parameters
 - **ticker** - The ticker to close
#### Returns
 - **GC_CHANNEL_OK** on success
<hr>

### gc_after()
```C
gc_channel* gc_after(gc_duration duration)
```
Returns a channel that will receive the current wall clock timestamp after at least the specified duration has passed. Useful for timing out operations.
#### Parameters
 - **duration** - The amount of time to wait before sending into the returned channel.
#### Returns
 - The pointer to the channel that will receive the timestamp after the duration has passed.
<hr>

### gc_after_function()
```C
gc_timer* gc_after_function(gc_duration duration, entry_function function, void* arg)
```
Waits for the specified duration before calling the provided function with the given argument as a goroutine. Returns a timer that can be canceled. It does not have a channel.
#### Parameters
 - **duration** - The amount of time to wait before calling the function.
 - **function** - The function to call after the duration has passed.
 - **arg** - The argument to pass to the function.
#### Returns
 - The pointer to the created `gc_timer` on success, `nullptr` on allocation failure.
<br><br>

## Context
### gc_background_context()
```C
gc_context* gc_background_context()
```
Returns an empty context that is never canceled, has no values, and has no deadline. It is typically used as the top-level context.
#### Returns
 - The pointer to an empty context
<hr>

### gc_todo_context()
```C
gc_context* gc_todo_context()__attribute__((warning("TODO Context")))
```
Returns an empty context that is never canceled, has no values, and has no deadline. It is typically used as a placeholder for when you don't yet know which context you need to use, or if one isn't available yet.
#### Returns
- The pointer to an empty context
<hr>

### gc_context_with_cancel()
```C
gc_context* gc_context_with_cancel(gc_context* parent)
```
Creates a new context with its own channel. This channel gets closed when [gc_context_cancel](#gc_context_cancel) is called with it as the argument, or when its parent context's `done` channel is closed.
#### Parameters
 - **parent** - The parent context to attach it to
#### Returns
 - The pointer to the new context on success, `nullptr` on allocation failure
<hr>

### gc_context_with_deadline()
```C
gc_context* gc_context_with_deadline(gc_context* parent, gc_mono_time deadline)
```
Creates a context that has a deadline attached to it. This context's `done` channel will be closed when the deadline expires, [gc_context_cancel](#gc_context_cancel) is called with it as the argument or when its parent context's `done` channel is closed.
#### Parameters
 - **parent** - The parent context to attach it to
 - **deadline** - The timestamp at/after which to cancel the context
#### Returns
 - The pointer to the new context on success, `nullptr` on allocation failure
<hr>

### gc_context_with_timeout()
```C
gc_context* gc_context_with_timeout(gc_context* parent, gc_duration timeout)
```
Creates a context with a deadline at `gc_monotonic_time_now() + timeout` using [gc_context_with_deadline](#gc_context_with_deadline).
#### Parameters
 - **parent** - The parent context to attach it to
 - **timeout** - The duration after which to cancel the context
#### Returns
 - The pointer to the new context on success, `nullptr` on allocation failure
<hr>

### gc_context_with_value()
```C
gc_context* gc_context_with_value(gc_context* parent, void* key, void* value)
```
Creates a context holding a key:value pair. This context is used to pass request-scoped data.
> [!NOTE]
> Both the key and the value are pointers and, as such, have to outlive the context. The key should be a private static variable so as to not have any collisions.
#### Parameters
 - **parent** - The parent context to attach it to
 - **key** - The pointer to the key
 - **value** - The pointer to the value
#### Returns
 - The pointer to the new context on success, `nullptr` on allocation failure
<hr>

### gc_context_cancel()
```C
void gc_context_cancel(gc_context* context)
```
Cancels all work done under the given context. This closes the context's `done` channel, which will unblock all goroutines waiting on it. It also cancels all child contexts created from this context. It does not wait until the work stops. It is idempotent
and can be called multiple times simultaneously. Any calls after the first do nothing.
#### Parameters
 - **context** - The context to cancel
<hr>

### gc_context_done()
```C
gc_channel* gc_context_done(gc_context* context)
```
Returns the Done channel of the given gc_context. This channel is closed when work done on behalf of this context should be canceled. Returns `nullptr` if the given context can never be canceled.

- [gc_context_with_cancel](#gc_context_with_cancel) closes Done when it is canceled manually.
- [gc_context_with_deadline](#gc_context_with_deadline) closes Done when the deadline expires.
- [gc_context_with_timeout](#gc_context_with_timeout) closes Done when the timeout elapses.
#### Parameters
 - **context** - The context to get the Done channel from
#### Returns
 - The pointer to the Done channel of the given context, or `nullptr` if it can never be canceled
<hr>

### gc_context_error()
```C
int gc_context_error(gc_context* context)
```
Returns the error code of the given gc_context. If the Done channel is not closed yet, it returns `GC_CONTEXT_NONE`.
#### Parameters
 - **context** - The context to get the error code from
#### Returns
 - `GC_CONTEXT_NONE` if the context is not canceled yet
 - `GC_CONTEXT_DEADLINE_EXCEEDED` if the context was canceled due to its deadline being exceeded
 - `GC_CONTEXT_CANCELED` if the context was canceled for any other reason
<hr>

### gc_context_value()
```C
void* gc_context_value(gc_context* context, void* key)
```
Returns the value associated with a given context for the key. If no value is associated with the key, it returns `nullptr`. It searches up the context tree until it finds a value for the key or reaches the root context.
#### Parameters
 - **context** - The context to search for the value in
 - **key** - The pointer to the key to search for
#### Returns
 - The pointer to the value associated with the key, or `nullptr` if no such key exists.
<hr>

### gc_context_free()
```C
void gc_context_free(gc_context* context)
```
Frees memory allocated to a context, including its Done channel. The Background and TODO contexts do not need to be freed.
> [!WARNING]
> Must be called after you finish using the context (or at the end of the program) to free the memory allocated to it, otherwise you'll get a memory leak.
>
> Freeing a context frees its Done channel as well, so make sure to only free it AFTER all goroutines waiting on it have read and acknowledged the closure of the channel, e.g. using a WaitGroup.
>
> Freeing a context cancels it, and its children, but it doesn't free the children. They have to be freed separately.
#### Parameters
 - **context** - The context to free
<br><br>

## Netpoller
Provides non-blocking TCP I/O. As of 0.2.0, it only supports Linux, using `epoll`. It is not supported on Windows or macOS yet.
### Limitations
- Only supports TCP sockets. UDP, Unix and other protocols are tbd.
- One reader and one writer per file descriptor at a time.
- Supports IPv4 only and has no DNS lookups. You must provide a numeric IPv4 address to connect to.
- Regular files are not supported because `epoll` cannot poll those. Only sockets and pipes are supported.
- `SIGPIPE` is ignored, so writing to a closed socket will return an error instead of crashing the program.
<hr>

### File Descriptors
The `fd` header provides the `gc_fd` struct, which is a wrapper around a file descriptor. It provides the following function for working with file descriptors:
#### gc_fd_wrap()
```C
gc_fd* gc_fd_wrap(int fd)
```
Wraps a file descriptor inside a newly allocated gc_fd, together with a new poller descriptor. Initializes the poller if it isn't already initialized.
> [!NOTE]
> Sets `O_NONBLOCK` on the file descriptor if not already set.
>
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **fd** - The file descriptor to wrap
##### Returns
 - The pointer to the newly allocated `gc_fd` on success, `nullptr` on failure
<hr>

#### gc_fd_read()
```C
ssize_t gc_fd_read(gc_fd *fd, void *buffer, size_t count)
```
Reads the specified number of bytes into the given buffer from a file descriptor.
> [!NOTE]
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **fd** - The file descriptor to read from
 - **buffer** - The buffer to read into
 - **count** - The number of bytes to read
##### Returns
 - The number of bytes read on success, `-1` on failure
<hr>

#### gc_fd_write()
```C
ssize_t gc_fd_write(gc_fd *fd, const void *buffer, size_t count)
```
Writes the specified number of bytes from the given buffer into a file descriptor.
> [!NOTE]
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **fd** - The file descriptor to write to
 - **buffer** - The buffer to write from
 - **count** - The number of bytes to write
##### Returns
 - The number of bytes written on success, `-1` on failure
<hr>

#### gc_fd_close()
```C
int gc_fd_close(gc_fd *fd)
```
Closes the file descriptor. Wakes any goroutines that are waiting to read/write. The last user of the file descriptor will then free the memory allocated to it and the inner poller descriptor.
> [!NOTE]
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **fd** - The file descriptor to close
##### Returns
 - `0` on success, `-1` on failure
<hr>

#### gc_fd_set_read_deadline()
```C
int gc_fd_set_read_deadline(gc_fd *fd, gc_mono_time deadline)
```
Sets a deadline for Read operations on a file descriptor. Once the deadline expires, any pending reads will be canceled, and no more read operations will be possible until the deadline is reset.
##### Parameters
 - **fd** - The file descriptor to set the read deadline on
 - **deadline** - The deadline in monotonic nanoseconds. `0` resets and clears the deadline.
##### Returns
 - `0` on success, `-1` on error
<hr>

#### gc_fd_set_write_deadline()
```C
int gc_fd_set_write_deadline(gc_fd *fd, gc_mono_time deadline)
```
Sets a deadline for Write operations on a file descriptor. Once the deadline expires, any pending writes will be canceled, and no more write operations will be possible until the deadline is reset.
##### Parameters
 - **fd** - The file descriptor to set the write deadline on
 - **deadline** - The deadline in monotonic nanoseconds. `0` resets and clears the deadline.
##### Returns
 - `0` on success, `-1` on error
<hr>

#### gc_fd_set_deadline()
```C
int gc_fd_set_deadline(gc_fd *fd, gc_mono_time deadline)
```
Sets a deadline for all operations on a file descriptor. Once the deadline expires, any pending operations will be canceled, and no more operations will be possible until the deadline is reset.
##### Parameters
 - **fd** - The file descriptor to set the deadline on
 - **deadline** - The deadline in monotonic nanoseconds. `0` resets and clears the deadline.
##### Returns
 - `0` on success, `-1` on error
<br><br>

### Network Operations
#### gc_net_listen()
```C
gc_fd* gc_net_listen(const char *ip, uint16_t port, int backlog)
```
Creates a TCP listener on the given IP address and port.
> [!NOTE]
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **ip** - The IP address to listen on, e.g. `"127.0.0.1"`
 - **port** - The port to listen on
 - **backlog** - The number of pending connection requests the queue can hold at once
##### Returns
 - The pointer to the newly created `gc_fd` wrapper around the network file descriptor on success, `nullptr` on failure
<hr>

#### gc_net_accept()
```C
gc_fd* gc_net_accept(gc_fd *listener)
```
Accepts a pending connection from a listener's queue. Blocks until a connection is available or the listener is closed.
> [!NOTE]
> Check the error number using errno if you need the reason for failure. For example, a server loop on error should check for `EMFILE` and `ENFILE` error codes, and back off for a moment, since it has run out of file descriptors.
##### Parameters
 - **listener** - The listener file descriptor to accept a connection from
##### Returns
 - The pointer to the newly created `gc_fd` wrapper around the network file descriptor on success, `nullptr` on failure.
<hr>

#### gc_net_dial()
```C
gc_fd* gc_net_dial(const char *ip, uint16_t port)
```
Connects to a listener on a given IP address and port
> [!NOTE]
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **ip** - The IP address to connect to, e.g. `"127.0.0.1"`
 - **port** - The port on which to dial
##### Returns
 - The pointer to the newly created `gc_fd` wrapper around the network file descriptor on success, `nullptr` on failure.
<hr>

#### gc_net_dial_context()
```C
gc_fd* gc_net_dial_context(gc_context* ctx, const char *ip, uint16_t port)
```
Connects to a listener on a given IP address and port, with a context that can cancel the operation. If the context is canceled before the connection is established, the dial will fail and return.

A background/to-do/value context is ignored. A deadline context has its deadline set as the Write deadline, a cancel context sets the Write deadline to a time in the past upon being canceled.

If the operation succeeds before the given context gets its error, any deadline is removed and the `gc_fd` is returned as normal.
> [!NOTE]
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **ctx** - The context to use for canceling the operation
 - **ip** - The IP address to connect to, e.g. `"127.0.0.1"`
 - **port** - The port on which to dial
##### Returns
 - The pointer to the newly created `gc_fd` wrapper around the network file descriptor on success, `nullptr` on failure.
<hr>

#### gc_net_get_port()
```C
int gc_net_get_port(gc_fd* fd)
```
Gets the port that the file descriptor is assigned to.
> [!NOTE]
> Check the error number using errno if you need the reason for failure.
##### Parameters
 - **fd** - The file descriptor to get the port from
##### Returns
 - The port number on success, `-1` on failure
<br><br>

## Macros
### Defer
Requires GNU extensions for `__attribute__((cleanup))`. C26 may add an official `defer` keyword, but until then, this is the best we can do. It is not as flexible as Go's `defer`, but it works for most cases.
#### GC_DEFER
```C
#define GC_DEFER(fn, arg)...
```
Runs a function upon exiting a scope. Similar to how `defer` works in Go, except for a few big differences.
1. It's block-scoped instead of function-scoped. This means that a GC_DEFER will run upon the execution leaving a statement if it's placed in one.
2. `1` means that it will run after every loop iteration.
3. It cannot capture variables, so you have to pass in a pointer. Not an issue in most cases.
4. If you reallocate a e.g. char buffer, defer will still see the old pointer, since the argument is only evaluated once. Pass a pointer to the pointer instead, or, if using it for freeing, use the provided dedicated [GC_DEFER_FREE_PTR](#gc_defer_free_ptr).
> [!NOTE]
> `longjmp`, `exit` and `abort` will not run the deferred functions.
>
> If you want to defer a function using the [syntactic sugar version of gc_go](#gc_go_macro) (i.e. with multiple arguments),
> use [GC_DEFER_ARGS](#gc_defer_args) instead.
##### Parameters
 - **fn** - The function to run upon exiting the scope. Must take a single argument of the type of `arg`.
 - **arg** - The argument to pass to the function when it is called.
<hr>

#### GC_DEFER_UNLOCK
```C
#define GC_DEFER_UNLOCK(mutex)...
```
Unlocks a [gc_mutex](#mutex) upon exiting a scope.
##### Parameters
 - **mutex** - The Mutex to unlock
<hr>

#### GC_DEFER_FREE
```C
#define GC_DEFER_FREE(ptr)...
```
Frees memory pointed to by `ptr` upon exiting a scope.
##### Parameters
 - **ptr** - The pointer to free
<hr>

#### GC_DEFER_FREE_PTR
```C
#define GC_DEFER_FREE_PTR(ptr)...
```
Frees memory pointed to by `*ptr` upon exiting a scope. Useful for freeing a pointer that you reallocate before the defer runs.

For example, if you have a `char* buffer` that you reallocate with `buffer = realloc(buffer, new_size)`, the original pointer will be lost and the defer will free the wrong pointer. Instead, use `GC_DEFER_FREE_PTR(&buffer)` to free the correct pointer.
##### Parameters
 - **ptr** - The pointer to the pointer to free
<hr>

#### GC_DEFER_DONE
```C
#define GC_DEFER_DONE(wg)...
```
Decrements the counter of a [gc_waitgroup](#waitgroup) upon exiting a scope.
##### Parameters
 - **wg** - The WaitGroup which counter to decrement
<hr>

#### GC_DEFER_FD_CLOSE
```C
#define GC_DEFER_FD_CLOSE(fd)...
```
Closes a file descriptor upon exiting a scope.
##### Parameters
 - **fd** - The file descriptor to close
<hr>

#### GC_DEFER_RW_UNLOCK
```C
#define GC_DEFER_RW_UNLOCK(rwlock)...
```
Unlocks a [gc_rw_mutex](#rwmutex) as a Writer upon exiting a scope. See [gc_rw_mutex_unlock](#gc_rw_mutex_unlock).
##### Parameters
 - **rwlock** - The RWMutex to unlock
<hr>

#### GC_DEFER_RW_RUNLOCK
```C
#define GC_DEFER_RW_RUNLOCK(rwlock)...
```
Unlocks a [gc_rw_mutex](#rwmutex) as a Reader upon exiting a scope. See [gc_rw_mutex_runlock](#gc_rw_mutex_runlock).
##### Parameters
 - **rwlock** - The RWMutex to unlock
<hr>

#### GC_DEFER_SEMAPHORE_RELEASE
```C
#define GC_DEFER_SEMAPHORE_RELEASE(sem, count)...
```
Releases `count` permits of a [gc_semaphore](#semaphore) upon exiting a scope. See [gc_semaphore_release](#gc_semaphore_release).
##### Parameters
 - **sem** - The Semaphore to release
 - **count** - The number of permits to release
<br><br>

### Syntactic Sugar
#### GC_GO_DECLARE
```C
#define GC_GO_DECLARE(fn, ...)...
```
Generate a wrapper for the function to be used in [GC_GO](#gc_go_macro).

You have to call it after the function declaration if you wish to use [GC_GO](#gc_go_macro).

```C
void worker(int id, const char *name) { ... }
GC_GO_DECLARE(worker, int, const char *)

for (int i = 0; i < 10; i++) {
   GC_GO(worker, i, "hi");
}
```
> [!NOTE]
> Supports up to 16 arguments. Functions without arguments still need a GC_GO_DECLARE.
##### Parameters
 - **fn** - The function to generate a wrapper for (identifier, not a pointer to the function).
 - **...** - The types of the arguments of the function, in order
<hr>

<a id="gc_go_macro"></a>
#### GC_GO
```C
#define GC_GO(function, ...)...
```
Starts a new goroutine with `GC_DEFAULT_STACK_SIZE` stack size.

Unlike the [gc_go](#gc_go) function, this is a macro that allows you to pass-by-value r-values and loop iteration-scoped values without storing them first.
> [!NOTE]
> The macro copies the arguments into a struct. Structs that are passed by value have their entire contents memcpy'd, which can get *very* slow for large structs. Prefer passing a pointer instead.
>
> Ensure that data which you pass-by-pointer outlives the goroutine that you pass them to, or, at the very least, copy the data out upon entry into the function if you can afford to do it.
##### Parameters
 - **function** - The function to run in the new goroutine. Must have its wrapper declared with [GC_GO_DECLARE](#gc_go_declare).
 - **...** - The arguments to pass to the function, in order.
##### Returns
 - `GC_SUCCESS` on success.
 - `GC_GOROUTINE_ALLOC_ERROR` if the goroutine could not be allocated.
 - `GC_STACK_ALLOC_ERROR` if the stack could not be allocated.
<hr>

<a id="gc_select_macro"></a>
#### GC_SELECT
```C
#define GC_SELECT(...)...
```
Waits on multiple channel operations using a macro, without a default case.

Lets a goroutine wait on multiple communication operations. Blocks until one of its cases can run, then it executes that case. Checks cases in random order for fairness.

```C
switch (GC_SELECT( GC_SEND_CASE(out, 1234), GC_RECEIVE_CASE(in, &recv) )) {
    case 0:
        ...
        break;
    case 1:
        ...
}
```

> [!WARNING]
> The maximum number of cases in a select is capped at 64. Don't use the macro for the block-forever empty <code>select {}</code>, instead use [gc_select](#gc_select).
>
> Due to the nature of the implementation, you won't be able to check the closed flag of the case. Use [GC_SELECT_EX](#gc_select_ex) instead if you need it.
##### Parameters
 - **...** - The cases to wait on, in order. Each case must be either a [GC_SEND_CASE](#gc_send_case) or a [GC_RECEIVE_CASE](#gc_receive_case).
##### Returns
 - The index of the winning case.
<hr>

#### GC_SELECT_EX
```C
#define GC_SELECT_EX(closed_out, ...)...
```
Same as [GC_SELECT](#gc_select_macro), but also sets the value at the given pointer to the value of the closed flag of the selected case. Similar to how the `ok` variable works in Go.
##### Parameters
 - **closed_out** - A boolean pointer at which to store the closed flag of the selected case.
 - **...** - The cases to wait on, in order. Each case must be either a [GC_SEND_CASE](#gc_send_case) or a [GC_RECEIVE_CASE](#gc_receive_case).
##### Returns
 - The index of the winning case.
<hr>

#### GC_SELECT_DEFAULT
```C
#define GC_SELECT_DEFAULT(...)...
```
Same as [GC_SELECT](#gc_select_macro), but has a default case.
##### Parameters
- **...** - The cases to wait on, in order. Each case must be either a [GC_SEND_CASE](#gc_send_case) or a [GC_RECEIVE_CASE](#gc_receive_case).
##### Returns
- The index of the winning case, -1 if no case is available (default).
<hr>

#### GC_SELECT_EX_DEFAULT
```C
#define GC_SELECT_EX_DEFAULT(closed_out, ...)...
```
Same as [GC_SELECT_EX](#gc_select_ex), but has a default case.
##### Parameters
- **closed_out** - A boolean pointer at which to store the closed flag of the selected case.
- **...** - The cases to wait on, in order. Each case must be either a [GC_SEND_CASE](#gc_send_case) or a [GC_RECEIVE_CASE](#gc_receive_case).
##### Returns
- The index of the winning case, -1 if no case is available (default).
<hr>

#### GC_RECEIVE_CASE
```C
#define GC_RECEIVE_CASE(chan, destination)...
```
Creates a Receive case for a select. Best used inside the [GC_SELECT](#gc_select_macro) macro, but can also be used to initialize cases for your own array to use with [gc_select](#gc_select).
##### Parameters
 - **chan** - The channel to receive from
 - **destination** - The pointer to where to place the received data
<hr>

#### GC_SEND_CASE
```C
#define GC_SEND_CASE(chan, value)...
```
Creates a Send case for a select. Best used inside the [GC_SELECT](#gc_select_macro) macro, but can also be used to initialize cases for your own array to use with [gc_select](#gc_select) as
long as they are in the same block. Supports r-values and loop-iteration-scoped variables.
##### Parameters
 - **chan** - The channel to send to
 - **value** - The value to send. Can be an r-value or a loop-iteration-scoped variable.
<hr>

#### GC_SEND
```C
#define GC_SEND(channel, data)...
```
Sends data into the channel using a macro. Allows you to send rvalues and loop-iteration-scoped variables without keeping them alive manually.
##### Parameters
 - **channel** - The channel to send data into.
 - **data** - The data to send. Can be an r-value or a loop-iteration-scoped variable.
##### Returns
 - `GC_CHANNEL_OK` on success.
 - `GC_CHANNEL_CLOSED` if the channel was closed.
<hr>

#### GC_DEFER_ARGS
```C
#define GC_DEFER_ARGS(fn, ...)
```
Runs a function upon exiting a scope. Used with [GC_GO_DECLARE](#gc_go_declare) to allow passing multiple typed arguments to the deferred function instead of one `void*`. See [GC_DEFER](#gc_defer) for more details.
##### Parameters
 - **fn** - The function to run upon exiting the scope. Must have its wrapper declared with [GC_GO_DECLARE](#gc_go_declare).
 - **...** - The arguments to pass to the function, in order.
<br><br>