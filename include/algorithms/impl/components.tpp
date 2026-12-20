#pragma once
#include "algorithms/components.hpp"

template <typename W>
DynamicArray<int> ConnectedComponents(const CSRGraph<W>& g){
    int n = g.VertexCount();
    DynamicArray<int> component(n);
    for(int v = 0; v < n; v++){
        component.Set(v, -1);
    }

    DynamicArray<int> queue(n);
    int current = 0;

    for(int start = 0; start < n; start++){
        if(component.Get(start) != -1){
            continue;
        }

        int head = 0;
        int tail = 0;
        queue.Set(tail++, start);
        component.Set(start, current);

        while(head < tail){
            int v = queue.Get(head++);
            for(int i = g.NeighborBegin(v); i < g.NeighborEnd(v); i++){
                int u = g.Target(i);
                if(component.Get(u) == -1){
                    component.Set(u, current);
                    queue.Set(tail++, u);
                }
            }
        }
        current++;
    }
    return component;
}

inline int CountComponents(const DynamicArray<int>& component){
    int count = 0;
    for(size_t i = 0; i < component.GetSize(); i++){
        if(component.Get(i) + 1 > count){
            count = component.Get(i) + 1;
        }
    }
    return count;
}
