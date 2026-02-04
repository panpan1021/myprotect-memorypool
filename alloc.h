#include"common.h"
#include"ThreadCache.h"
#include"CentrolCache.h"
#include"PageCache.h"
static void* ConcurrentAlloc(size_t size);
static void  ConcurrentFree(void* ptr, size_t size);