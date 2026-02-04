#include"PageCache.h"
PageCache PageCache::_instance;
Span* PageCache::NewSpan(size_t size) {
	assert(size > 0);
	//如果大于128页直接去堆申请
	if (size >= NPAGES) {
		void* ptr = SystemAlloc(size);
		Span* retSpan = (Span*)ptr;
		retSpan->_n = size;
		retSpan->_pageid = (PAGE_ID)ptr >> PAGE_SHIFT;
		_IdToSpanMap[retSpan->_pageid] = retSpan;
		return retSpan;
	}
	if (!_spanlist[size].Empty()) {
		Span* k = _spanlist->PopFront();
		for (PAGE_ID i = 0; i < k->_n; i++) {
			_IdToSpanMap[k->_pageid + i] = k;
		}
		return k;
	}
	for (int i = size + 1; i < NPAGES; i++)
	{
		if (!_spanlist[i].Empty()) {
			Span* k = _spanPool.New();
			Span* tar = _spanlist[i].PopFront();
			k->_pageid = tar->_pageid;
			k->_n = size;
			tar->_n -= size;
			tar->_pageid += size;
			//建立页与span的映射
			for (PAGE_ID i = 0; i < k->_n; i++) {
				_IdToSpanMap[k->_pageid + i] = k;
			}
			//建立剩下span的首尾页与span的映射，以便于合并
			_IdToSpanMap[tar->_pageid] = tar;
			_IdToSpanMap[tar->_pageid + tar->_n - 1] = tar;
			_spanlist[tar->_n].Pushfront(tar);
			return k;
		}
	}
	Span* bigSpan = _spanPool.New();
	void* ptr = SystemAlloc(NPAGES - 1);
	bigSpan->_pageid = (PAGE_ID)ptr >> PAGE_SHIFT;
	bigSpan->_n = NPAGES - 1;

	_spanlist[bigSpan->_n].Pushfront(bigSpan);
	return NewSpan(size);
}
Span* PageCache:: ObjToSpanMap(void* obj) {
	PAGE_ID id = (PAGE_ID)obj >> PAGE_SHIFT;
	std::unique_lock<std::mutex> lock(_pagemutex);//stl用时加锁，避免pagecache中的数据关系发生改变
	auto ret= _IdToSpanMap.find(id);
	if (ret != _IdToSpanMap.end()) {
		return ret->second;
	}
	assert(false);
	return nullptr;
}
void PageCache::RealeaseSpanToPageCache(Span* span) {
	//如果大于128页直接还给堆
	if (span->_n >= NPAGES) {
		void* ptr = (void*)(span->_pageid << PAGE_SHIFT);
		SystemFree(ptr);
		 _spanPool.Delete(span);
		return;
	}
	//向前合并
	while (1) {
		PAGE_ID prevId = span->_pageid - 1;
		auto ret = _IdToSpanMap.find(prevId);
		if (ret == _IdToSpanMap.end())break;
		Span* prevSpan = ret->second;
		if (prevSpan->_isUse == true)break;
		if (prevSpan->_n + span->_n > NPAGES - 1)break;
		span->_pageid = prevSpan->_pageid;
		span->_n += prevSpan->_n;
		_spanlist[prevSpan->_n].Erase(prevSpan);
		_IdToSpanMap[span->_pageid + span->_n - 1] = span;
		_spanPool.Delete( prevSpan);
	}
	//向后合并
	while (1) {
		PAGE_ID nextId = span->_pageid + span->_n;
		auto ret = _IdToSpanMap.find(nextId);
		if (ret ==_IdToSpanMap.end())break;
		Span* nextSpan = _IdToSpanMap[nextId];
		if (nextSpan->_isUse==true)break;
		if (nextSpan->_n + span->_n > NPAGES - 1)break;
		span->_n += nextSpan->_n;
		_spanlist[nextSpan->_n].Erase(nextSpan);
		_IdToSpanMap[span->_pageid + span->_n - 1] = span;
		_spanPool.Delete(nextSpan);
	}
	_spanlist[span->_n].Pushfront(span);
}