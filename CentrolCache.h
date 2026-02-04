#pragma once
#include"common.h"
struct Span
{
	PAGE_ID  _pageid=0;//
	size_t _n=0;
	Span* pre=nullptr;
	Span* next=nullptr;
	size_t _objSize = 0;
	size_t _count=0;
	void* _free=nullptr;
	bool _isUse=false;
};
class SpanList
{
public:
	SpanList()  {
		_head = _spanPool.New();
		_head->next = _head;
		_head->pre = _head;
	}
	Span*& Gethead() {
		return _head;
	}
	bool Empty() {
		return _head;
	}
	Span* PopFront() {
		Span* front = _head->next;
		Erase(front);
		return front;
	}
	void Pushfront(Span* tmp);
	void Insert(Span*, Span*);
	void Erase(Span*);
private:
	Span* _head;
	static ObjectPool<Span> _spanPool;
public:
	std::mutex _mutex;
};
//中心缓存只有一个，单例模式
class CentrolCache
{
public:
	 static CentrolCache& GetInstance() {
		return _Instance;
	}
	 size_t FetchObj(void*& , void*& , size_t , size_t);
	 Span* GetNon_emptyspan(size_t,size_t );
	 void ReleaseListToSpans(void*, size_t);
    CentrolCache(CentrolCache& a) = delete;
	CentrolCache& operator=(CentrolCache& a) = delete;
private:
	CentrolCache() = default;
	~CentrolCache() = default;
	SpanList* _spanlist[NFREELISTS];
private:
	static CentrolCache _Instance;
};


