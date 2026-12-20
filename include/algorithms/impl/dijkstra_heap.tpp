#pragma once
#include "algorithms/dijkstra_heap.hpp"

template <typename W>
DynamicArray<W> DijkstraHeap(const CSRGraph<W>& g, int source){
    int n = g.VertexCount();
    if(source < 0 || source >= n){
        throw std::invalid_argument("Вершина вне диапазона");
    }

    W inf = std::numeric_limits<W>::max();
    DynamicArray<W> dist(n);
    for(int v = 0; v < n; v++){
        dist.Set(v, inf);
    }
    dist.Set(source, W());

    struct Item{
        W dist;
        int vertex;
        bool operator<(const Item& other) const{
            return dist > other.dist;
        }
    };

    std::priority_queue<Item> heap;
    heap.push(Item{W(), source});

    while(!heap.empty()){
        Item top = heap.top();
        heap.pop();
        W d = top.dist;
        int v = top.vertex;
        if(d > dist.Get(v)){
            continue;
        }

        for(int i = g.NeighborBegin(v); i < g.NeighborEnd(v); i++){
            int u = g.Target(i);
            W w = g.Weight(i);
            if(w < W()){
                throw std::invalid_argument("Отрицательный вес ребра");
            }
            if(d + w < dist.Get(u)){
                dist.Set(u, d + w);
                heap.push(Item{d + w, u});
            }
        }
    }
    return dist;
}
