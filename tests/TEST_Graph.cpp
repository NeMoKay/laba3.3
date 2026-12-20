#include "Fixtures.hpp"

using Neighbors = std::vector<std::pair<int, int>>;

TEST_F(CSR_Fixture, constructor_and_counts){
    EXPECT_EQ(undirected->VertexCount(), 5) << "Ожидалось 5 вершин. По факту : " << undirected->VertexCount();
    EXPECT_EQ(undirected->EdgeCount(), 5) << "В неориентированном графе ребро должно считаться один раз. Ожидалось 5. По факту : " << undirected->EdgeCount();
    EXPECT_FALSE(undirected->IsDirected()) << "Граф должен быть неориентированным";
    EXPECT_TRUE(undirected->IsBuilt()) << "После Build() граф должен быть собран";

    EXPECT_EQ(directed->VertexCount(), 4) << "Ожидалось 4 вершины. По факту : " << directed->VertexCount();
    EXPECT_EQ(directed->EdgeCount(), 4) << "Ожидалось 4 ребра. По факту : " << directed->EdgeCount();
    EXPECT_TRUE(directed->IsDirected()) << "Граф должен быть ориентированным";

    EXPECT_EQ(empty_graph->VertexCount(), 0) << "Ожидалось 0 вершин. По факту : " << empty_graph->VertexCount();
    EXPECT_EQ(empty_graph->EdgeCount(), 0) << "Ожидалось 0 рёбер. По факту : " << empty_graph->EdgeCount();

    EXPECT_FALSE(not_built->IsBuilt()) << "До Build() граф не должен считаться собранным";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф---\n" << show_graph(*undirected);
        std::cout << "\n---Ориентированный граф---\n" << show_graph(*directed);
        std::cout << "\n---Пустой граф---\n" << show_graph(*empty_graph);
    }
}

class CSRUndirectedNeighborsParamTest : public CSR_Fixture,
                                     public testing::WithParamInterface<std::tuple<int, Neighbors>>{};

TEST_P(CSRUndirectedNeighborsParamTest, undirected_neighbors_and_degree){
    auto [v, expected] = GetParam();

    EXPECT_EQ(undirected->Degree(v), (int)expected.size()) << "Для вершины " << v << " ожидалась степень " << expected.size() << ". По факту : " << undirected->Degree(v);
    EXPECT_EQ(neighbors_of(*undirected, v), expected) << "Неверные соседи или веса у вершины " << v;

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф---\n" << show_graph(*undirected);
    }
}

INSTANTIATE_TEST_SUITE_P(UndirectedNeighbors, CSRUndirectedNeighborsParamTest, testing::Values(
    std::make_tuple(0, Neighbors{{1, 4}, {3, 2}}),
    std::make_tuple(1, Neighbors{{0, 4}, {2, 1}}),
    std::make_tuple(2, Neighbors{{1, 1}, {4, 5}}),
    std::make_tuple(3, Neighbors{{0, 2}, {4, 3}}),
    std::make_tuple(4, Neighbors{{3, 3}, {2, 5}})
));

class CSRDirectedRangeParamTest : public CSR_Fixture,
                                  public testing::WithParamInterface<std::tuple<int, int, int, Neighbors>>{};

TEST_P(CSRDirectedRangeParamTest, directed_ranges_and_neighbors){
    auto [v, begin, end, expected] = GetParam();

    EXPECT_EQ(directed->NeighborBegin(v), begin) << "Для вершины " << v << " ожидалось начало промежутка " << begin << ". По факту : " << directed->NeighborBegin(v);
    EXPECT_EQ(directed->NeighborEnd(v), end) << "Для вершины " << v << " ожидался конец промежутка " << end << ". По факту : " << directed->NeighborEnd(v);
    EXPECT_EQ(directed->Degree(v), end - begin) << "Степень вершины " << v << " должна равняться длине промежутка";
    EXPECT_EQ(neighbors_of(*directed, v), expected) << "Неверные соседи или веса у вершины " << v;

    if (testing::Test::HasFailure()){
        std::cout << "\n---Ориентированный граф---\n" << show_graph(*directed);
    }
}

INSTANTIATE_TEST_SUITE_P(DirectedRanges, CSRDirectedRangeParamTest, testing::Values(
    std::make_tuple(0, 0, 1, Neighbors{{1, 4}}),
    std::make_tuple(1, 1, 3, Neighbors{{2, 5}, {3, 7}}),
    std::make_tuple(2, 3, 3, Neighbors{}),
    std::make_tuple(3, 3, 4, Neighbors{{0, 2}})
));

TEST_F(CSR_Fixture, directed_edge_only_one_way){
    EXPECT_EQ(neighbors_of(*directed, 2), Neighbors{}) << "В ориентированном графе у вершины 2 не должно быть обратного ребра в 1";
    EXPECT_EQ(neighbors_of(*directed, 0), (Neighbors{{1, 4}})) << "В ориентированном графе у вершины 0 не должно быть обратного ребра в 3";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Ориентированный граф---\n" << show_graph(*directed);
    }
}

TEST_F(CSR_Fixture, undirected_edge_both_ways){
    Neighbors from_0 = neighbors_of(*undirected, 0);
    Neighbors from_1 = neighbors_of(*undirected, 1);

    EXPECT_NE(std::find(from_0.begin(), from_0.end(), std::make_pair(1, 4)), from_0.end()) << "Должно быть ребро 0 -> 1 весом 4";
    EXPECT_NE(std::find(from_1.begin(), from_1.end(), std::make_pair(0, 4)), from_1.end()) << "Должно быть обратное ребро 1 -> 0 весом 4";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф---\n" << show_graph(*undirected);
    }
}

TEST_F(CSR_Fixture, isolated_and_empty_graphs){
    for (int v = 0; v < isolated->VertexCount(); ++v){
        EXPECT_EQ(isolated->Degree(v), 0) << "У вершины " << v << " без рёбер ожидалась степень 0. По факту : " << isolated->Degree(v);
        EXPECT_EQ(isolated->NeighborBegin(v), isolated->NeighborEnd(v)) << "У вершины " << v << " без рёбер промежуток должен быть пустым";
    }
    EXPECT_TRUE(empty_graph->IsBuilt()) << "Пустой граф должен собираться без ошибок";
    EXPECT_EQ(isolated->EdgeCount(), 0) << "Ожидалось 0 рёбер. По факту : " << isolated->EdgeCount();

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф без рёбер---\n" << show_graph(*isolated);
        std::cout << "\n---Пустой граф---\n" << show_graph(*empty_graph);
    }
}

TEST_F(CSR_Fixture, loops_and_multi_edges){
    CSRGraph<int> g(2, true);
    g.AddEdge(0, 0, 3);
    g.AddEdge(0, 1, 1);
    g.AddEdge(0, 1, 9);
    g.Build();

    EXPECT_EQ(g.Degree(0), 3) << "Петля и две параллельные дуги дают степень 3. По факту : " << g.Degree(0);
    EXPECT_EQ(neighbors_of(g, 0), (Neighbors{{0, 3}, {1, 1}, {1, 9}})) << "Петля и кратные рёбра должны сохраниться в порядке добавления";
    EXPECT_EQ(g.EdgeCount(), 3) << "Ожидалось 3 ребра. По факту : " << g.EdgeCount();

    CSRGraph<int> u(1, false);
    u.AddEdge(0, 0, 7);
    u.Build();
    EXPECT_EQ(u.Degree(0), 2) << "Петля в неориентированном графе добавляет к степени 2. По факту : " << u.Degree(0);
    EXPECT_EQ(u.EdgeCount(), 1) << "Петля должна считаться одним ребром. По факту : " << u.EdgeCount();

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф с петлёй и кратными рёбрами---\n" << show_graph(g);
        std::cout << "\n---Неориентированный граф с петлёй---\n" << show_graph(u);
    }
}

TEST_F(CSR_Fixture, rebuild_after_add_edge){
    EXPECT_THROW(not_built->Degree(0), std::invalid_argument) << "До Build() чтение должно бросать исключение";

    not_built->Build();
    EXPECT_EQ(neighbors_of(*not_built, 0), (Neighbors{{1, 1}})) << "После Build() должно появиться ребро 0 -> 1";

    not_built->AddEdge(1, 2, 3);
    EXPECT_FALSE(not_built->IsBuilt()) << "После AddEdge граф должен снова стать несобранным";
    EXPECT_THROW(not_built->NeighborBegin(1), std::invalid_argument) << "После AddEdge без Build() чтение должно бросать исключение";

    not_built->Build();
    EXPECT_EQ(neighbors_of(*not_built, 1), (Neighbors{{2, 3}})) << "После повторной сборки должно появиться ребро 1 -> 2";
    EXPECT_EQ(neighbors_of(*not_built, 0), (Neighbors{{1, 1}})) << "Старое ребро 0 -> 1 не должно пропасть после пересборки";
    EXPECT_EQ(not_built->EdgeCount(), 2) << "Ожидалось 2 ребра. По факту : " << not_built->EdgeCount();

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф после пересборки---\n" << show_graph(*not_built);
    }
}

TEST_F(CSR_Fixture, double_weights){
    auto from_1 = neighbors_of(*graph_double, 1);

    ASSERT_EQ(from_1.size(), 2u) << "У вершины 1 ожидалось 2 соседа. По факту : " << from_1.size();
    EXPECT_EQ(from_1[0].first, 0);
    EXPECT_DOUBLE_EQ(from_1[0].second, 2.5) << "Ожидался вес 2.5. По факту : " << from_1[0].second;
    EXPECT_EQ(from_1[1].first, 2);
    EXPECT_DOUBLE_EQ(from_1[1].second, 0.5) << "Ожидался вес 0.5. По факту : " << from_1[1].second;

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф с весами double---\n" << show_graph(*graph_double);
    }
}

TEST_F(CSR_Fixture, not_built_throws){
    EXPECT_THROW(not_built->Degree(0), std::invalid_argument) << "Degree до Build() должен бросать исключение";
    EXPECT_THROW(not_built->NeighborBegin(0), std::invalid_argument) << "NeighborBegin до Build() должен бросать исключение";
    EXPECT_THROW(not_built->NeighborEnd(0), std::invalid_argument) << "NeighborEnd до Build() должен бросать исключение";
    EXPECT_THROW(not_built->Target(0), std::invalid_argument) << "Target до Build() должен бросать исключение";
    EXPECT_THROW(not_built->Weight(0), std::invalid_argument) << "Weight до Build() должен бросать исключение";
    EXPECT_THROW(CSRGraph<int>(-1), std::invalid_argument) << "Отрицательное число вершин должно бросать исключение";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Несобранный граф---\n" << show_graph(*not_built);
    }
}

class CSRInvalidVertexParamTest : public CSR_Fixture,
                                  public testing::WithParamInterface<int>{};

TEST_P(CSRInvalidVertexParamTest, invalid_vertex_throws){
    int bad = GetParam();

    EXPECT_THROW(undirected->Degree(bad), std::invalid_argument) << "Ожидается std::invalid_argument при Degree(" << bad << ")";
    EXPECT_THROW(undirected->NeighborBegin(bad), std::invalid_argument) << "Ожидается std::invalid_argument при NeighborBegin(" << bad << ")";
    EXPECT_THROW(undirected->NeighborEnd(bad), std::invalid_argument) << "Ожидается std::invalid_argument при NeighborEnd(" << bad << ")";
    EXPECT_THROW(undirected->AddEdge(bad, 0, 1), std::invalid_argument) << "Ожидается std::invalid_argument при AddEdge(" << bad << ", 0, 1)";
    EXPECT_THROW(undirected->AddEdge(0, bad, 1), std::invalid_argument) << "Ожидается std::invalid_argument при AddEdge(0, " << bad << ", 1)";
    EXPECT_EQ(undirected->EdgeCount(), 5) << "Неудачный AddEdge не должен добавлять рёбра. По факту : " << undirected->EdgeCount();

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф при проверке вершины " << bad << "---\n" << show_graph(*undirected);
    }
}

INSTANTIATE_TEST_SUITE_P(InvalidVertices, CSRInvalidVertexParamTest, testing::Values(-100, -1, 5, 6, 1000));

class CSRInvalidEdgeIndexParamTest : public CSR_Fixture,
                                     public testing::WithParamInterface<int>{};

TEST_P(CSRInvalidEdgeIndexParamTest, invalid_edge_index_throws){
    int bad = GetParam();

    EXPECT_THROW(undirected->Target(bad), std::invalid_argument) << "Ожидается std::invalid_argument при Target(" << bad << ")";
    EXPECT_THROW(undirected->Weight(bad), std::invalid_argument) << "Ожидается std::invalid_argument при Weight(" << bad << ")";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф при проверке индекса " << bad << "---\n" << show_graph(*undirected);
    }
}

INSTANTIATE_TEST_SUITE_P(InvalidEdgeIndices, CSRInvalidEdgeIndexParamTest, testing::Values(-100, -1, 10, 11, 1000));
