#ifndef LOADER_H
#define LOADER_H

#include "cache.h"
#include "http.h"

int loader_start(CacheEntry *entry, HttpRequest *request);

#endif