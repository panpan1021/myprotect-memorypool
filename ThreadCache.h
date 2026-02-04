#pragma once
#include"common.h"
class ThreadCache
{
public:
	//要申请多大的空间
	void* Allocate(size_t size);
		//要释放多大的空间
	void DeAllocate(void* ptr, size_t size);
	void* FetchFromCentralCache(size_t, size_t );
	void ListTooLong(FreeList&, size_t);
private:
	FreeList _freelist[NFREELISTS];
};
static _declspec(thread) ThreadCache* pTLSThreadCache = nullptr;