#include"ThreadCache.h"
#include"CentrolCache.h"
void* ThreadCache::Allocate(size_t size) {
	assert(size < MAX_BYTES);
	//对齐之后的内存
	size_t alignSize = SizeCalculate::Roundup(size);
	//桶编号
	size_t index = SizeCalculate::Index(size);
	if (_freelist[index].Empty()) {
		return FetchFromCentralCache(index, alignSize);
	}
	else {
		return _freelist[index].Pop();
	}
};
void ThreadCache::DeAllocate(void* ptr, size_t size) {
	assert(ptr);
	assert(size < MAX_BYTES);
	size_t alignSize = SizeCalculate::Roundup(size);
	size_t index = SizeCalculate::Index(size);
	_freelist[index].Push(ptr);
	if (_freelist[index].Getmaxsize() < _freelist[index].Getsize()) {
		ListTooLong(_freelist[index], size);
	}
}
void* ThreadCache::FetchFromCentralCache(size_t index, size_t size) {
	size_t applynum = min(_freelist[index].Getmaxsize(), (int)Numcalculate(size));
	if (applynum == _freelist[index].Getmaxsize());
	_freelist[index].Getmaxsize()++;
	void* start;
	void* end;
	size_t actualnum = CentrolCache::GetInstance().FetchObj(start, end, applynum, size);
	assert(actualnum > 0);
	if (actualnum == 1)_freelist[index].Push(start);
	else {
		_freelist[index].RangePush(start, end);
	}
	return start;
}
void ThreadCache::ListTooLong(FreeList& list, size_t size) {
	void* start = nullptr;
	void* end = nullptr;
	list.RangePop(start, end,list.Getmaxsize());
	CentrolCache::GetInstance().ReleaseListToSpans(start, size);
}