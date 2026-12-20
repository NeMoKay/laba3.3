#pragma once
#include "dynamicarray.hpp"

template <typename T >
DynamicArray<T>::DynamicArray() : data(nullptr), size(0) {}

template <typename T >
DynamicArray<T>::DynamicArray(size_t count) : data(new T[count]), size(count) {}

template <typename T>
template <size_t N>
DynamicArray<T>::DynamicArray(T (&arr)[N]) : DynamicArray(N){
    for(size_t i = 0; i < size; i++){
        data[i] = arr[i];
    }
}

template <typename T >
DynamicArray<T>::DynamicArray(const DynamicArray<T> & array) : size(array.size){
    data = new T[size];
    for(size_t i = 0; i < size; i++){
        data[i] = array.data[i];
    }
}

template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray<T>& other){
    if(this == &other){
        return *this;
    }
    T* new_data = new T[other.size];
    for(size_t i = 0; i < other.size; i++){
        new_data[i] = other.data[i];
    }
    delete[] data;
    data = new_data;
    size = other.size;
    return *this;
}

template <typename T >
T DynamicArray<T>::Get(size_t index) const{
    if(index >= size){
        throw std::invalid_argument("Ошибка индекса");
    }
    return data[index];
}

template <typename T >
void DynamicArray<T>::Set(size_t index, T value){
    if(index >= size){
        throw std::invalid_argument("Ошибка индекса");
    }
    data[index] = value;
}

template <typename T >
void DynamicArray<T>::Resize(size_t newSize){
    T *new_data = new T[newSize];
    if(size != 0){
        for(size_t i = 0; i < newSize; i++){
            if(i == size-1){
                new_data[i] = data[i];
                break;
            }
            new_data[i] = data[i];
        }
    }
    
    delete[] data;
    data = new_data;
    size = newSize;
}

template <typename T >
size_t DynamicArray<T>::GetSize() const{
    return size;
}

template <typename T >
T DynamicArray<T>::operator[](size_t index) const{
    return Get(index); 
}

template <typename T >
DynamicArray<T>::~DynamicArray(){
    delete[] data;
}

template <typename T>
DynamicArray<T>::Iterator::Iterator(T* ptr) : ptr(ptr) {}

template <typename T>
T DynamicArray<T>::Iterator::operator*() const{ 
    return *ptr; 
}

template <typename T>
typename DynamicArray<T>::Iterator& DynamicArray<T>::Iterator::operator++(){ 
    ptr++; 
    return *this; 
}

template <typename T>
bool DynamicArray<T>::Iterator::operator!=(const Iterator& other) const{ 
    return ptr != other.ptr;
}

template <typename T>
typename DynamicArray<T>::Iterator DynamicArray<T>::begin() const{ 
    return Iterator(data); 
}

template <typename T>
typename DynamicArray<T>::Iterator DynamicArray<T>::end() const{ 
    return Iterator(data + size); 
}