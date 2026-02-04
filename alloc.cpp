#include"alloc.h"
static void* ConcurrentAlloc(size_t size) {
	if (size > MAX_BYTES) {
		size_t alignSize = SizeCalculate::Roundup(size);
		size_t kpage = alignSize >> PAGE_SHIFT;
		//Ïòpage cacheÉêÇëkpageÒ³µÄspan
		PageCache::GetInstance()._pagemutex.lock();
		Span* span = PageCache::GetInstance().NewSpan(size);
		PageCache::GetInstance()._pagemutex.unlock();
		void* ptr = (void*)(span->_pageid << PAGE_SHIFT);
		return ptr;
	}
	else {
		if (pTLSThreadCache == nullptr) {
			static std::mutex tcMutex;
			static ObjectPool<ThreadCache> tcPool;
			tcMutex.lock();
			pTLSThreadCache = tcPool.New();
			tcMutex.unlock();
		}
		std::cout << std::this_thread::get_id() << ":" << pTLSThreadCache << std::endl;
		return pTLSThreadCache->Allocate(size);
	}
}
static void  ConcurrentFree(void* ptr) {
	Span* span = PageCache::GetInstance().ObjToSpanMap(ptr);
	size_t size = span->_objSize;
	if (size > MAX_BYTES) {
		Span* span = PageCache::GetInstance().ObjToSpanMap(ptr);
		PageCache::GetInstance()._pagemutex.lock();
		PageCache::GetInstance().RealeaseSpanToPageCache(span);
		PageCache::GetInstance()._pagemutex.unlock();
	}
	else {
		assert(pTLSThreadCache);
		pTLSThreadCache->DeAllocate(ptr, size);
	}
}