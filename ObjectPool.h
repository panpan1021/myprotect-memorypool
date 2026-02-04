#pragma once
#include<iostream>
#include<new>
#include<cstdlib>
#include"common.h"
template<class T>
class ObjectPool {
public:
	ObjectPool() {
		_memory = nullptr;
		_freeList = nullptr;
		_remainBytes = 0;
	}
	T* New(){
		T* obj = _memory;
		if (_freeList) {
			obj = _freeList;
			_freeList = *_freeList;
			
}
		else {
			if (_remainBytes < sizeof(T)) {
				_memory = malloc(1024 * 8);
				if (_memory = nullptr) {
					throw std::bad_alloc();
				}
			}

			int size = max(sizeof(T), sizeof(void**));
			_memory += size;;
			_remainBytes -= size;
		}
		new(obj)T;
       	return obj;
}
	void* Delete(T* tmp) {
		tmp->~T();
		*(void**)tmp=*_freeList
		_freeList = tmp;
	}
	
private:
	char* _memory;
	char* _freeList;
	int _remainBytes;
};