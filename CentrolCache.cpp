#include"CentrolCache.h"
#include"PageCache.h"
CentrolCache CentrolCache::_Instance;
void SpanList::Insert(Span* pos, Span* newSpan)
{
	assert(pos);
	assert(newSpan);
	Span* prev = pos->pre;
	prev->next = newSpan;
	newSpan->pre = prev;
	newSpan->next = pos;
	pos->pre = newSpan;
}

void SpanList::Erase(Span* pos)
{
	assert(pos);
	assert(pos != _head); //不能删除哨兵位的头结点
	Span* prev = pos->pre;
	Span* next = pos->next;
	prev->next = next;
	next->pre = prev;
}
void SpanList::Pushfront(Span* tmp) {
	Insert(_head, tmp);
}
//中心缓存给线程缓存分配所需要的内存，如果index中有非空的span，则直接在这个span中把内存给线程缓存，如果这个index是空的，则需要再向pagecache要
size_t CentrolCache:: FetchObj(void*& start, void*& end, size_t applynum, size_t size) {
	size_t index = SizeCalculate::Index(size);
	_spanlist[index]->_mutex.lock();
	Span* span = GetNon_emptyspan(index,size);
	start = span->_free;
	end = start;
	int i = 0,actual=1;
	while (i < applynum - 1 && Nextobj(end)) {
		end = Nextobj(end);
		i++;
		actual++;
	}
	span->_free = Nextobj(end);
	Nextobj(end) = nullptr;
	span->_count += actual;
	_spanlist[index]->_mutex.unlock();
	return actual;
}
//获得一个非空的span给thread
Span* CentrolCache:: GetNon_emptyspan(size_t index,size_t size) {
     Span* head=_spanlist[index]->Gethead();
	 while (head) {
		 if (head->_free)return head;
		 else {
			 head = head->next;
		 }
	 }
	 _spanlist[index]->_mutex.unlock();
	 PageCache::GetInstance()._pagemutex.lock();
	 Span* apply_span = PageCache::GetInstance().NewSpan(size);
	 apply_span->_objSize = size;
	 PageCache::GetInstance()._pagemutex.unlock();
	 size_t bytes = apply_span->_pageid << PAGE_SHIFT;
     char* start = (char*)apply_span;
	 char* end = start + bytes;
	 char* tail = start + size;
	 apply_span->_free = start;
	 while (tail < end) {
		 Nextobj(start) = tail;
		 start = tail;
		 tail += size;
	 }
	 Nextobj(start) = nullptr;
	 apply_span->next = _spanlist[index]->Gethead()->next;
	 _spanlist[index]->Gethead() = apply_span;

	 return apply_span;
}
//将获得的自由链表回收回span
void CentrolCache:: ReleaseListToSpans(void* start, size_t n) {
	size_t index = SizeCalculate::Index(n);
	//对spanlist做操作必须保证原子性
	_spanlist[index]->_mutex.lock();
	while (start) {
		void* next = Nextobj(start);
		Span* span = PageCache::GetInstance().ObjToSpanMap(start);
		Nextobj(start) = span->_free;
		span->_free = start;
		span->_count--;
		if (span->_count == 0) {
			_spanlist[index]->Erase(span);
			span->_free = nullptr;
			span->next = nullptr;
			span->pre = nullptr;
			//释放桶锁，以便于其他线程做自己的事，因为span已经从spanlist中移除，因此不用担心其他线程对这个span进行操作
			_spanlist[index]->_mutex.unlock();
			PageCache::GetInstance()._pagemutex.lock();
			PageCache::GetInstance().RealeaseSpanToPageCache(span);
			PageCache::GetInstance()._pagemutex.unlock();
			_spanlist[index]->_mutex.lock();
		}
		start = next;
	}
	_spanlist[index]->_mutex.unlock();
}