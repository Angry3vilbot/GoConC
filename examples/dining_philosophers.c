// package main
//
// import (
//     "sync"
//     "time"
// )
//
// func eat(wg *sync.WaitGroup, fm chan struct{}, forks map[int]chan int, index int) {
//     defer wg.Done()
//
//     fm <- struct{}{}
//     println(index+1, " wants to eat.")
//     forks[index] <- 1
//     println(index+1, " took fork ", index+1)
//     forks[(index+1)%len(forks)] <- 1
//     println(index+1, " took fork ", (index+1)%len(forks)+1)
//     println(index+1, " eating...")
//
//     time.Sleep(time.Second * 5)
//
//     <-forks[index]
//     <-forks[(index+1)%len(forks)]
//     <-fm
//     println(index+1, " done!")
// }
//
// func main() {
//     waitGroup := sync.WaitGroup{}
//     numberOfThreads := 5
//     footMan := make(chan struct{}, numberOfThreads-1)
//     forks := make(map[int]chan int)
//
//     waitGroup.Add(numberOfThreads)
//     for i := 0; i < numberOfThreads; i++ {
//         forks[i] = make(chan int, 1)
//     }
//     for i := 0; i < numberOfThreads; i++ {
//         go eat(&waitGroup, footMan, forks, i)
//     }
//
//     waitGroup.Wait()
// }

#include <goconc.h>
#include <stdio.h>
#include <stdlib.h>

#include "goconc/defer.h"
#include "goconc/sugar_macros.h"

void eat(gc_waitgroup* wg, gc_channel* fm, int index, gc_channel** forks, int number_of_threads) {
    GC_DEFER_DONE(wg);

    int dummy = 1;
    gc_send(fm, &dummy);
    printf("%d wants to eat.\n", index + 1);
    gc_send(forks[index], &dummy);
    printf("%d took fork %d\n", index + 1, index + 1);
    gc_send(forks[(index + 1) % number_of_threads], &dummy);
    printf("%d took fork %d\n", index + 1, (index + 1) % number_of_threads + 1);

    printf("%d eating...\n", index + 1);
    gc_sleep(5 * GC_SECOND);

    gc_receive(forks[index], &dummy);
    gc_receive(forks[(index + 1) % number_of_threads], &dummy);
    gc_receive(fm, &dummy);
    printf("%d done!\n", index + 1);
}
GC_GO_DECLARE(eat, gc_waitgroup*, gc_channel*, int, gc_channel**, int)

int gc_user_main() {
    gc_waitgroup* wait_group = gc_wg_make();
    int numberOfThreads = 5;
    // Empty struct has a size of 0, which is not allowed.
    // Allowing size 0 wouldn't change much since you cannot memcpy a nullptr, and passing in an empty struct
    // is more trouble than it is worth.
    gc_channel* foot_man = gc_make(sizeof(int), numberOfThreads - 1);
    gc_channel* forks[numberOfThreads];

    gc_wg_add(wait_group, numberOfThreads);
    for (int i = 0; i < numberOfThreads; i++) {
        forks[i] = gc_make(sizeof(int), 1);
    }
    for (int i = 0; i < numberOfThreads; i++) {
        GC_GO(eat, wait_group, foot_man, i, forks, numberOfThreads);
    }

    gc_wg_wait(wait_group);
    // Cleanup
    gc_wg_free(wait_group);
    gc_free(foot_man);
    for (int i = 0; i < numberOfThreads; i++) {
        gc_free(forks[i]);
    }

    return 0;
}