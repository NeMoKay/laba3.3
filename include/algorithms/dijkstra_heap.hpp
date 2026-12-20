#pragma once

#include <limits>
#include <queue>
#include <stdexcept>
#include "csrgraph.hpp"
#include "dynamicarray.hpp"

template <typename W>
DynamicArray<W> DijkstraHeap(const CSRGraph<W>& g, int source);

#include "impl/dijkstra_heap.tpp"
