#pragma once

#include <iostream>
#include <cstddef>
#include <string>

#include <stdexcept>

template <typename T>
class DynamicArray{
private:
    T* data;
    size_t size;
public:
    DynamicArray();
    DynamicArray(size_t count);
    
    template <size_t N>
    DynamicArray(T (&arr)[N]);
    
    DynamicArray(const DynamicArray<T> & array);
    DynamicArray<T>& operator=(const DynamicArray<T>& other);

    T Get(size_t index) const;
    void Set(size_t index, T value);
    void Resize(size_t newSize);
    size_t GetSize() const;
    T operator[](size_t index) const;

    ~DynamicArray();

    class Iterator{
    private:
        T* ptr;
    public:
        Iterator(T* ptr);
        T operator*() const;
        Iterator& operator++();
        bool operator!=(const Iterator& other) const;
    };

    Iterator begin() const;
    Iterator end() const;
};

#include "impl/dynamicarray.tpp"
