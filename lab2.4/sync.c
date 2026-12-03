#define _GNU_SOURCE

#include "sync.h"
#include <stdbool.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <linux/futex.h>
#include <errno.h>
#include <stdlib.h>

static bool cas(atomic_int *ptr, int expected, int desired) {
    return atomic_compare_exchange_strong_explicit(ptr, &expected, desired, memory_order_acquire, memory_order_relaxed);
}

void spin_init(SpinLock *lock) {
    atomic_init(&lock->state, 0);
}

void spin_lock(SpinLock *lock) {
    while (!cas(&lock->state, 0, 1)) {

    }
}

void spin_unlock(SpinLock *lock) {
    atomic_store_explicit(&lock->state, 0, memory_order_release);
}

void mutex_init(Mutex *mutex) {
    atomic_init(&mutex->state, 0);
}

void mutex_lock(Mutex *mutex) {
    while (!cas(&mutex->state, 0, 1)) {
        long ret = syscall(SYS_futex, &mutex->state, FUTEX_WAIT_PRIVATE, 1, NULL, NULL, 0);

        if (ret == -1 && errno != EAGAIN && errno != EINTR) {
            _exit(EXIT_FAILURE);
        }
    }
}

void mutex_unlock(Mutex *mutex) {
    atomic_store_explicit(&mutex->state, 0, memory_order_release);

    syscall(SYS_futex, &mutex->state, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0);
}

