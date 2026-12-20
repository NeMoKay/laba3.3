#pragma once

#include "csrgraph.hpp"
#include "dynamicarray.hpp"

template <typename W>
DynamicArray<int> ConnectedComponents(const CSRGraph<W>& g);

int CountComponents(const DynamicArray<int>& component);

#include "impl/components.tpp"
