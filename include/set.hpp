#pragma once
#include "avltree.hpp"





template <typename T>
class Set{
private:
    AVLTree<T> tree;
public:
    Set() = default;
    Set(const Set<T>& other) = default;
    Set(Set<T>&& other) noexcept = default;
    Set<T>& operator=(const Set<T>& other) = default;
    Set<T>& operator=(Set<T>&& other) noexcept = default;
    ~Set() = default;

    void insert(const T& item);
    void remove(const T& item);
    bool contains(const T& item) const;

    int len() const;
    bool IsEmpty() const;

    bool If_Set_in(const Set<T>& other) const;
    bool operator==(const Set<T>& other) const;
    bool operator!=(const Set<T>& other) const;
    
    


};

#include "impl/set.tpp"
