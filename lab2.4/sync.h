#ifndef SYNC_H
#define SYNC_H

#include <stdatomic.h>

typedef struct {
    atomic_int state;
} SpinLock;

typedef struct {
    atomic_int state;
} Mutex;

void spin_init(SpinLock *lock);
void spin_lock(SpinLock *lock);
void spin_unlock(SpinLock *lock);

void mutex_init(Mutex *mutex);
void mutex_lock(Mutex *mutex);
void mutex_unlock(Mutex *mutex);

#endif