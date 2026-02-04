#pragma once
#include<iostream>
#include<mutex>
#include<algorithm>
#include <cassert>
#include<unordered_map>
#include"ObjectPool.h"
#ifdef __WIN64
typedef unsigned long long PAGE_ID;
#else
typedef size_t PAGE_ID;
#endif
#ifdef _WIN32
#include <windows.h>
#else
// ...
#endif
//将指针转化为二级指针

static void*& Nextobj(void* obj) {
	return *(void**)obj;
}
//内存大小，thread的最大容量
static const size_t	MAX_BYTES = 256 * 1024;
//桶的数量
static const size_t NFREELISTS = 208;
static const size_t NPAGES = 129;
static const size_t PAGE_SHIFT = 13;
inline static void*SystemAlloc(size_t kpage){
#ifdef _WIN32
	void* ptr = VirtualAlloc(0, kpage << 13, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
	//linux下运行
#endif
	if (ptr == nullptr)
		throw std::bad_alloc();
	return ptr;
}
inline static void SystemFree(void* ptr) {
#ifdef _WIN32
	VirtualFree(ptr, 0, MEM_RELEASE);
#else
	//linux下运行
#endif
}
class FreeList
{
public:
	FreeList() {
		_freelist = nullptr;
		_maxsize = 1;
		_size = 0;
	}
	void Push(void* obj) {
		assert(obj);
		if (_freelist) {
			Nextobj(obj) = _freelist;
			_freelist = obj;
		}
		else _freelist = obj;
	}
	void* Pop() {
		assert(_freelist);
		void* obj = _freelist;
		_freelist = Nextobj(_freelist);
		return obj;
	}
	bool Empty() {
		return _freelist;
	}
	void RangePush(void* start, void* end) {
		Nextobj(end) = _freelist;
		_freelist = start;
	}
	void RangePop(void*& start, void*& end, size_t n) {
		assert(n <= _size);
		start = end = _freelist;
		for (int i = 0; i < n - 1; i++) {
			end = Nextobj(end);
		}
		_freelist = Nextobj(end);
		Nextobj(end) = nullptr;
		_size -= n;
	}
	size_t& Getmaxsize() {
		return _maxsize;
	}
	size_t Getsize() {
		return _size;
	}
private:
	void* _freelist;
	size_t  _maxsize;
	size_t _size;
};
class SizeCalculate
{
public:
	static int bucket[5] ;
	static inline size_t Roundup(size_t bytes) {
		if (bytes <= 128) {
			return _Roundup(bytes, 8);
		}
		else if (bytes <= 1024) {
			return _Roundup(bytes, 16);
		}
		else if (bytes <= 8 * 1024) {
			return _Roundup(bytes, 128);
		}
		else if (bytes <= 64 * 1024) {
			return _Roundup(bytes, 1024);
		}
		else  {
			return _Roundup(bytes, 8 * 1024);
		}
	}
	static inline size_t Index(size_t bytes){
		if (bytes <= 128) {
			return _Index(bytes, 8)+bucket[0];
	}
		else if (bytes <= 1024) {
			return _Index(bytes-128, 16)+bucket[1];
		}
		else if (bytes <= 8 * 1024) {
			return _Index(bytes-1024, 128)+bucket[2];
		}
		else if (bytes <= 64 * 1024) {
			return _Index(bytes-8*1024, 1024)+bucket[3];
		}
		else if (bytes <= 256 * 1024) {
			return _Index(bytes-64*1024, 8 * 1024)+bucket[4];
		}
		else {
			assert(false);
			return -1;
		}
	}
	//位运算写法
	static inline size_t _Roundup(size_t bytes, size_t alignNum){
		return (bytes + alignNum - 1) & ~(alignNum - 1);
	}
	//向上取整：（a+n-1）/n，a对n的向上取整，这里的右移相当于除法
	static inline size_t _Index(size_t bytes, size_t alignShift)
	{
		return ((bytes + (1 << alignShift) - 1) >> alignShift) - 1;
	}

};

 static size_t Numcalculate(size_t size) {
	 assert(size > 0);
	 int num = MAX_BYTES / size;
	 if (num < 2)num = 2;
	 if (num > 512)num = 512;
	 return num;
 }
