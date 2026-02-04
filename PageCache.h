#pragma once
#include"CentrolCache.h"
class PageCache
{
public:
	static PageCache& GetInstance() { return _instance; }
	Span* NewSpan(size_t);
	Span* ObjToSpanMap(void*);
	void RealeaseSpanToPageCache(Span*);
	PageCache(PageCache& a) = delete;
	PageCache& operator=(PageCache& a) = delete;
	std::mutex _pagemutex;
private:
	SpanList _spanlist[NPAGES];
	std::unordered_map<PAGE_ID, Span*> _IdToSpanMap;
	ObjectPool<Span> _spanPool;
private:
	PageCache() = default;
	~PageCache() = default;
	static PageCache _instance;
};