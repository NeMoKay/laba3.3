#pragma once
#include "csrgraph.hpp"



template <typename W>
void CSRGraph<W>::check_vertex(int v) const{
    if(v >= vertex_count || v < 0){
        throw std::invalid_argument("Вершина вне диапазона");
    }
}

template <typename W>
void CSRGraph<W>::check_built() const{
    if(built == 0){
        throw std::invalid_argument("CSR не собран");
    }
}

template <typename W>
void CSRGraph<W>::push_edge(int from, int to, const W& weight){
    check_vertex(from);
    check_vertex(to);
    Edge new_edge(from, to, weight);
    edges.Resize(edges.GetSize() + 1);
    edges.Set(edges.GetSize() - 1, new_edge);
}

//------------


template <typename W>
CSRGraph<W>::CSRGraph(int vertex_count, bool directed) : vertex_count(vertex_count), directed(directed){
    if(vertex_count < 0){
        throw std::invalid_argument("Отрицательное число вершин");
    }
}

template <typename W>
void CSRGraph<W>::AddEdge(int from, int to, const W& weight){
    push_edge(from, to, weight);
    if(!directed){
        push_edge(to, from, weight);
    }
    built = false;
}


template <typename W>
void CSRGraph<W>::Build(){
    offsets = DynamicArray<int>(vertex_count + 1);
    for(int v = 0; v <= vertex_count; v++){
        offsets.Set(v, 0);
    }
    for(size_t i = 0; i < edges.GetSize(); i++){
        int from = edges[i].from;
        offsets.Set(from + 1, offsets[from + 1] + 1);
    }

    for(int v = 1; v <= vertex_count; v++){
        offsets.Set(v, offsets[v] + offsets[v - 1]);
    }

    targets = DynamicArray<int>(edges.GetSize());
    weights = DynamicArray<W>(edges.GetSize());
    DynamicArray<int> pos = offsets;
    for(size_t i = 0; i < edges.GetSize(); i++){
        int from = edges[i].from;
        int place = pos[from];
        targets.Set(place, edges[i].to);
        weights.Set(place, edges[i].weight);
        pos.Set(from, place + 1);
    }

    built = true;
}

template <typename W>
int CSRGraph<W>::VertexCount() const{
    return vertex_count;
}

template <typename W>
int CSRGraph<W>::EdgeCount() const{
    if(directed){
        return (int)edges.GetSize();
    }
    return (int)edges.GetSize() / 2;
}

template <typename W>
bool CSRGraph<W>::IsDirected() const{
    return directed;
}

template <typename W>
bool CSRGraph<W>::IsBuilt() const{
    return built;
}
template <typename W>
int CSRGraph<W>::Degree(int v) const{
    check_vertex(v);
    check_built();
    return offsets[v + 1] - offsets[v];
}

template <typename W>
int CSRGraph<W>::NeighborBegin(int v) const{
    check_vertex(v);
    check_built();
    return offsets[v];
}

template <typename W>
int CSRGraph<W>::NeighborEnd(int v) const{
    check_vertex(v);
    check_built();
    return offsets[v + 1];
}

template <typename W>
int CSRGraph<W>::Target(int i) const{
    check_built();
    if(i < 0 || i >= (int)targets.GetSize()){
        throw std::invalid_argument("Индекс ребра вне диапазона");
    }
    return targets[i];
}

template <typename W>
W CSRGraph<W>::Weight(int i) const{
    check_built();
    if(i < 0 || i >= (int)weights.GetSize()){
        throw std::invalid_argument("Индекс ребра вне диапазона");
    }
    return weights[i];
}
