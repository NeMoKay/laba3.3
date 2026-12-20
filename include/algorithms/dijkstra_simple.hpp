#pragma once

#include <limits>
#include <stdexcept>
#include "csrgraph.hpp"
#include "dynamicarray.hpp"

template <typename W>
DynamicArray<W> DijkstraSimple(const CSRGraph<W>& g, int source);

#include "impl/dijkstra_simple.tpp"
