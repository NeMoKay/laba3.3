#pragma once

#include <gtest/gtest.h>
#include <string>
#include <tuple>
#include <vector>
#include <cmath>
#include <fstream>
#include <cstdio>
#include <algorithm>
#include <limits>
#include <random>
#include "avltree.hpp"
#include "set.hpp"
#include "csrgraph.hpp"
#include "algorithms/components.hpp"
#include "algorithms/dijkstra_simple.hpp"
#include "algorithms/dijkstra_heap.hpp"


inline int double_val(int x){ return x * 2; }
inline int inc1(int x){ return x + 1; }
inline int inc2(int x){ return x + 2; }
inline int inc3(int x){ return x + 3; }

inline bool is_big(int x){ return x > 60; }
inline int sum_func(int x, int acc){ return x + acc; }
inline int lab_reduce_func(int x1, int x2){ return 2 * x1 + 3 * x2; }


struct Person{
    int id;
    std::string firstName;
    std::string lastName;

    bool operator<(const Person& other) const{ return id < other.id; }
    bool operator>(const Person& other) const{ return id > other.id; }
    bool operator==(const Person& other) const{
        return id == other.id && firstName == other.firstName && lastName == other.lastName;
    }
    bool operator!=(const Person& other) const{ return !(*this == other); }
};

inline std::ostream& operator<<(std::ostream& os, const Person& p){
    return os << "Person{id=" << p.id << ", " << p.firstName << " " << p.lastName << "}";
}

template <typename Key, typename Value>
inline std::string show_tree(const AVLTree<Key, Value>& tree){
    if (tree.IsEmpty()){
        return "[Пустое дерево]\n";
    }
    std::string res = "[len=" + std::to_string(tree.len()) + " | LKP: ";
    for (auto it = tree.GetIterator(); it.HasNext(); it.Next()){
        res += "(" + std::to_string(it.GetCurrentKey()) + ":" + std::to_string(it.GetCurrentItem()) + ") ";
    }
    res += "]\n";
    return res;
}

inline std::string show_tree(const AVLTree<std::string, std::string>& tree){
    if (tree.IsEmpty()){
        return "[Пустое дерево]\n";
    }
    std::string res = "[len=" + std::to_string(tree.len()) + " | LKP: ";
    for (auto it = tree.GetIterator(); it.HasNext(); it.Next()){
        res += "(" + it.GetCurrentKey() + ":" + it.GetCurrentItem() + ") ";
    }
    res += "]\n";
    return res;
}

template <typename T>
inline std::string show_set(const Set<T>& s){
    if (s.IsEmpty()){
        return "{Пустое множество}\n";
    }
    std::string res = "{len=" + std::to_string(s.len()) + " | элементы: ";
    for (int i = 0; i < s.len(); ++i){
        if (s.contains(i)){
            res += std::to_string(i) + " ";
        }
    }
    res += "}\n";
    return res;
}

class AVL_Fixture : public testing::Test{
protected:
    int keys_int[5] ={42, 52, 69, 67, 228};
    int vals_int[5] ={420, 520, 690, 670, 2280};

    AVLTree<int, int>* empty_tree;
    AVLTree<int, int>* tree_int;
    AVLTree<int, int>* orig_tree_int;
    AVLTree<double, double>* tree_double;
    AVLTree<std::string, std::string>* tree_str;

    void SetUp() override{
        empty_tree = new AVLTree<int, int>();
        tree_int = new AVLTree<int, int>();
        orig_tree_int = new AVLTree<int, int>();
        tree_double = new AVLTree<double, double>();
        tree_str = new AVLTree<std::string, std::string>();

        for (int i = 0; i < 5; ++i){
            tree_int->insert(keys_int[i], vals_int[i]);
            orig_tree_int->insert(keys_int[i], vals_int[i]);
        }

        tree_double->insert(1.5, 10.5);
        tree_double->insert(2.5, 20.5);
        tree_double->insert(0.5, 5.5);

        tree_str->insert("b", "второй");
        tree_str->insert("a", "первый");
        tree_str->insert("c", "третий");
    }

    void TearDown() override{
        delete empty_tree;
        delete tree_int;
        delete orig_tree_int;
        delete tree_double;
        delete tree_str;
    }
};

class Set_Fixture : public testing::Test{
protected:
    int data_A[5] ={42, 52, 69, 67, 228};
    int data_B[3] ={52, 69, 228};
    int data_C[3] ={1, 2, 3};

    Set<int>* empty_set;
    Set<int>* set_A;
    Set<int>* set_B;
    Set<int>* set_C;
    Set<std::string>* set_str;

    void SetUp() override{
        empty_set = new Set<int>();
        set_A = new Set<int>();
        set_B = new Set<int>();
        set_C = new Set<int>();
        set_str = new Set<std::string>();

        for (int x : data_A) set_A->insert(x);
        for (int x : data_B) set_B->insert(x);
        for (int x : data_C) set_C->insert(x);

        set_str->insert("красный");
        set_str->insert("зеленый");
        set_str->insert("синий");
    }

    void TearDown() override{
        delete empty_set;
        delete set_A;
        delete set_B;
        delete set_C;
        delete set_str;
    }
};

template <typename W>
inline std::vector<std::pair<int, W>> neighbors_of(const CSRGraph<W>& g, int v){
    std::vector<std::pair<int, W>> res;
    for (int i = g.NeighborBegin(v); i < g.NeighborEnd(v); ++i){
        res.push_back({g.Target(i), g.Weight(i)});
    }
    return res;
}

template <typename W>
inline std::string show_graph(const CSRGraph<W>& g){
    std::string res = "[V=" + std::to_string(g.VertexCount()) + " E=" + std::to_string(g.EdgeCount());
    res += g.IsDirected() ? " ориентированный" : " неориентированный";
    if (!g.IsBuilt()){
        return res + " | не собран]\n";
    }
    res += " |";
    for (int v = 0; v < g.VertexCount(); ++v){
        res += " " + std::to_string(v) + ":";
        for (int i = g.NeighborBegin(v); i < g.NeighborEnd(v); ++i){
            res += " " + std::to_string(g.Target(i)) + "/" + std::to_string(g.Weight(i));
        }
        res += ";";
    }
    res += "]\n";
    return res;
}

class CSR_Fixture : public testing::Test{
protected:
    CSRGraph<int>* empty_graph;
    CSRGraph<int>* undirected;
    CSRGraph<int>* directed;
    CSRGraph<int>* isolated;
    CSRGraph<int>* not_built;
    CSRGraph<double>* graph_double;

    void SetUp() override{
        empty_graph = new CSRGraph<int>(0, true);
        empty_graph->Build();

        undirected = new CSRGraph<int>(5, false);
        undirected->AddEdge(0, 1, 4);
        undirected->AddEdge(1, 2, 1);
        undirected->AddEdge(0, 3, 2);
        undirected->AddEdge(3, 4, 3);
        undirected->AddEdge(2, 4, 5);
        undirected->Build();

        directed = new CSRGraph<int>(4, true);
        directed->AddEdge(1, 2, 5);
        directed->AddEdge(0, 1, 4);
        directed->AddEdge(1, 3, 7);
        directed->AddEdge(3, 0, 2);
        directed->Build();

        isolated = new CSRGraph<int>(3, false);
        isolated->Build();

        not_built = new CSRGraph<int>(3, true);
        not_built->AddEdge(0, 1, 1);

        graph_double = new CSRGraph<double>(3, false);
        graph_double->AddEdge(0, 1, 2.5);
        graph_double->AddEdge(1, 2, 0.5);
        graph_double->Build();
    }

    void TearDown() override{
        delete empty_graph;
        delete undirected;
        delete directed;
        delete isolated;
        delete not_built;
        delete graph_double;
    }
};

template <typename W>
inline std::vector<W> to_vector(const DynamicArray<W>& arr){
    std::vector<W> res;
    for (size_t i = 0; i < arr.GetSize(); ++i){
        res.push_back(arr.Get(i));
    }
    return res;
}

template <typename W>
inline std::string show_array(const DynamicArray<W>& arr){
    std::string res = "[";
    for (size_t i = 0; i < arr.GetSize(); ++i){
        if (arr.Get(i) == std::numeric_limits<W>::max()){
            res += " inf";
        }
        else{
            res += " " + std::to_string(arr.Get(i));
        }
    }
    res += " ]\n";
    return res;
}

inline CSRGraph<long long> random_graph(int seed, int n, int m, bool directed){
    std::mt19937 rng(seed);
    CSRGraph<long long> g(n, directed);
    for (int k = 0; k < m; ++k){
        g.AddEdge(rng() % n, rng() % n, rng() % 100);
    }
    g.Build();
    return g;
}

class Algo_Fixture : public CSR_Fixture{
protected:
    CSRGraph<int>* split_graph;
    CSRGraph<int>* negative;
    CSRGraph<int>* shortcut;

    void SetUp() override{
        CSR_Fixture::SetUp();

        split_graph = new CSRGraph<int>(7, false);
        split_graph->AddEdge(0, 1, 4);
        split_graph->AddEdge(1, 2, 1);
        split_graph->AddEdge(0, 3, 2);
        split_graph->AddEdge(3, 4, 3);
        split_graph->AddEdge(2, 4, 5);
        split_graph->AddEdge(5, 5, 1);
        split_graph->Build();

        negative = new CSRGraph<int>(2, false);
        negative->AddEdge(0, 1, -1);
        negative->Build();

        shortcut = new CSRGraph<int>(3, false);
        shortcut->AddEdge(0, 1, 10);
        shortcut->AddEdge(0, 2, 1);
        shortcut->AddEdge(2, 1, 1);
        shortcut->Build();
    }

    void TearDown() override{
        delete split_graph;
        delete negative;
        delete shortcut;
        CSR_Fixture::TearDown();
    }
};
