#pragma once
#include "algorithms/dijkstra_simple.hpp"

template <typename W>
DynamicArray<W> DijkstraSimple(const CSRGraph<W>& g, int source){
    int n = g.VertexCount();
    if(source < 0 || source >= n){
        throw std::invalid_argument("Вершина вне диапазона");
    }

    W inf = std::numeric_limits<W>::max();
    DynamicArray<W> dist(n);
    DynamicArray<bool> used(n);
    for(int v = 0; v < n; v++){
        dist.Set(v, inf);
        used.Set(v, false);
    }
    dist.Set(source, W());

    for(int step = 0; step < n; step++){
        int v = -1;
        for(int i = 0; i < n; i++){
            if(!used.Get(i) && dist.Get(i) != inf && (v == -1 || dist.Get(i) < dist.Get(v))){
                v = i;
            }
        }
        if(v == -1){
            break;
        }
        used.Set(v, true);

        for(int i = g.NeighborBegin(v); i < g.NeighborEnd(v); i++){
            int u = g.Target(i);
            W w = g.Weight(i);
            if(w < W()){
                throw std::invalid_argument("Отрицательный вес ребра");
            }
            if(dist.Get(v) + w < dist.Get(u)){
                dist.Set(u, dist.Get(v) + w);
            }
        }
    }
    return dist;
}
