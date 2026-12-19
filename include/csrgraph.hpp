#pragma once
#include <stdexcept>
#include "dynamicarray.hpp"


template <typename W>
class CSRGraph{
private:
    struct Edge{
        int from;
        int to;
        W weight;
    };

    int vertex_count;
    bool directed;
    bool built = false;

    DynamicArray<Edge> edges;
    int edge_count = 0;

    DynamicArray<int> offsets;
    DynamicArray<int> targets;
    DynamicArray<W> weights;

    void check_vertex(int v) const;
    void check_built() const;
    void push_edge(int from, int to, const W& weight);

public:
    CSRGraph(int vertex_count, bool directed = true);

    void AddEdge(int from, int to, const W& weight);
    void Build();

    int VertexCount() const;
    int EdgeCount() const;
    bool IsDirected() const;
    bool IsBuilt() const;

    int Degree(int v) const;
    int NeighborBegin(int v) const;
    int NeighborEnd(int v) const;
    int Target(int i) const;
    W Weight(int i) const;
};


#include "impl/csrgraph.tpp"
