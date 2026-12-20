#include "Fixtures.hpp"

using Ints = std::vector<int>;

const int INF = std::numeric_limits<int>::max();

TEST_F(Algo_Fixture, components_connected){
    DynamicArray<int> comp = ConnectedComponents(*undirected);

    EXPECT_EQ(to_vector(comp), (Ints{0, 0, 0, 0, 0})) << "Все вершины связаны рёбрами и должны быть в компоненте 0";
    EXPECT_EQ(CountComponents(comp), 1) << "Ожидалась 1 компонента. По факту : " << CountComponents(comp);

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф---\n" << show_graph(*undirected);
        std::cout << "\n---Компоненты---\n" << show_array(comp);
    }
}

TEST_F(Algo_Fixture, components_with_loop_and_isolated){
    DynamicArray<int> comp = ConnectedComponents(*split_graph);

    EXPECT_EQ(to_vector(comp), (Ints{0, 0, 0, 0, 0, 1, 2})) << "Вершина с петлёй и одинокая вершина должны быть отдельными компонентами";
    EXPECT_EQ(CountComponents(comp), 3) << "Ожидалось 3 компоненты. По факту : " << CountComponents(comp);

    Set<int> numbers;
    for (size_t i = 0; i < comp.GetSize(); ++i){
        numbers.insert(comp.Get(i));
    }
    EXPECT_EQ(numbers.len(), CountComponents(comp)) << "Число разных номеров должно совпадать с CountComponents. По факту : " << numbers.len();

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф из трёх компонент---\n" << show_graph(*split_graph);
        std::cout << "\n---Компоненты---\n" << show_array(comp);
    }
}

TEST_F(Algo_Fixture, components_empty_and_isolated){
    DynamicArray<int> empty_comp = ConnectedComponents(*empty_graph);
    DynamicArray<int> isolated_comp = ConnectedComponents(*isolated);

    EXPECT_EQ(empty_comp.GetSize(), 0u) << "У пустого графа массив компонент должен быть пустым";
    EXPECT_EQ(CountComponents(empty_comp), 0) << "У пустого графа ожидалось 0 компонент. По факту : " << CountComponents(empty_comp);
    EXPECT_EQ(to_vector(isolated_comp), (Ints{0, 1, 2})) << "Каждая вершина без рёбер должна быть своей компонентой";
    EXPECT_EQ(CountComponents(isolated_comp), 3) << "Ожидалось 3 компоненты. По факту : " << CountComponents(isolated_comp);

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф без рёбер---\n" << show_graph(*isolated);
        std::cout << "\n---Компоненты---\n" << show_array(isolated_comp);
    }
}

TEST_F(Algo_Fixture, components_not_built_throws){
    EXPECT_THROW(ConnectedComponents(*not_built), std::invalid_argument) << "Компоненты несобранного графа должны бросать исключение";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Несобранный граф---\n" << show_graph(*not_built);
    }
}

class ComponentsSameParamTest : public Algo_Fixture,
                                public testing::WithParamInterface<std::tuple<int, int, bool>>{};

TEST_P(ComponentsSameParamTest, same_component){
    auto [a, b, same] = GetParam();
    DynamicArray<int> comp = ConnectedComponents(*split_graph);

    EXPECT_EQ(comp.Get(a) == comp.Get(b), same) << "Вершины " << a << " и " << b << (same ? " должны" : " не должны") << " быть в одной компоненте";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф из трёх компонент---\n" << show_graph(*split_graph);
        std::cout << "\n---Компоненты---\n" << show_array(comp);
    }
}

INSTANTIATE_TEST_SUITE_P(SameComponent, ComponentsSameParamTest, testing::Values(
    std::make_tuple(0, 4, true),
    std::make_tuple(1, 3, true),
    std::make_tuple(2, 2, true),
    std::make_tuple(0, 5, false),
    std::make_tuple(4, 6, false),
    std::make_tuple(5, 6, false)
));

class DijkstraUndirectedParamTest : public Algo_Fixture,
                                 public testing::WithParamInterface<std::tuple<int, Ints>>{};

TEST_P(DijkstraUndirectedParamTest, undirected_distances){
    auto [source, expected] = GetParam();
    DynamicArray<int> simple = DijkstraSimple(*undirected, source);
    DynamicArray<int> heap = DijkstraHeap(*undirected, source);

    EXPECT_EQ(to_vector(simple), expected) << "DijkstraSimple дал неверные расстояния от вершины " << source;
    EXPECT_EQ(to_vector(heap), expected) << "DijkstraHeap дал неверные расстояния от вершины " << source;

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф---\n" << show_graph(*undirected);
        std::cout << "\n---Simple---\n" << show_array(simple);
        std::cout << "\n---Heap---\n" << show_array(heap);
    }
}

INSTANTIATE_TEST_SUITE_P(UndirectedDistances, DijkstraUndirectedParamTest, testing::Values(
    std::make_tuple(0, Ints{0, 4, 5, 2, 5}),
    std::make_tuple(1, Ints{4, 0, 1, 6, 6}),
    std::make_tuple(2, Ints{5, 1, 0, 7, 5}),
    std::make_tuple(3, Ints{2, 6, 7, 0, 3}),
    std::make_tuple(4, Ints{5, 6, 5, 3, 0})
));

class DijkstraDirectedParamTest : public Algo_Fixture,
                                  public testing::WithParamInterface<std::tuple<int, Ints>>{};

TEST_P(DijkstraDirectedParamTest, directed_distances){
    auto [source, expected] = GetParam();
    DynamicArray<int> simple = DijkstraSimple(*directed, source);
    DynamicArray<int> heap = DijkstraHeap(*directed, source);

    EXPECT_EQ(to_vector(simple), expected) << "DijkstraSimple дал неверные расстояния от вершины " << source;
    EXPECT_EQ(to_vector(heap), expected) << "DijkstraHeap дал неверные расстояния от вершины " << source;

    if (testing::Test::HasFailure()){
        std::cout << "\n---Ориентированный граф---\n" << show_graph(*directed);
        std::cout << "\n---Simple---\n" << show_array(simple);
        std::cout << "\n---Heap---\n" << show_array(heap);
    }
}

INSTANTIATE_TEST_SUITE_P(DirectedDistances, DijkstraDirectedParamTest, testing::Values(
    std::make_tuple(0, Ints{0, 4, 9, 11}),
    std::make_tuple(1, Ints{9, 0, 5, 7}),
    std::make_tuple(2, Ints{INF, INF, 0, INF}),
    std::make_tuple(3, Ints{2, 6, 11, 0})
));

TEST_F(Algo_Fixture, dijkstra_unreachable){
    DynamicArray<int> simple = DijkstraSimple(*split_graph, 0);
    DynamicArray<int> heap = DijkstraHeap(*split_graph, 0);
    DynamicArray<int> from_loop = DijkstraHeap(*split_graph, 5);

    EXPECT_EQ(to_vector(simple), (Ints{0, 4, 5, 2, 5, INF, INF})) << "До вершин 5 и 6 пути нет, ожидалось inf";
    EXPECT_EQ(to_vector(heap), (Ints{0, 4, 5, 2, 5, INF, INF})) << "До вершин 5 и 6 пути нет, ожидалось inf";
    EXPECT_EQ(to_vector(from_loop), (Ints{INF, INF, INF, INF, INF, 0, INF})) << "Из вершины с петлёй достижима только она сама";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф из трёх компонент---\n" << show_graph(*split_graph);
        std::cout << "\n---Simple от 0---\n" << show_array(simple);
        std::cout << "\n---Heap от 0---\n" << show_array(heap);
        std::cout << "\n---Heap от 5---\n" << show_array(from_loop);
    }
}

TEST_F(Algo_Fixture, dijkstra_shortcut){
    DynamicArray<int> simple = DijkstraSimple(*shortcut, 0);
    DynamicArray<int> heap = DijkstraHeap(*shortcut, 0);

    EXPECT_EQ(simple.Get(1), 2) << "Путь 0 -> 2 -> 1 длиной 2 короче прямого ребра 10. По факту : " << simple.Get(1);
    EXPECT_EQ(heap.Get(1), 2) << "Путь 0 -> 2 -> 1 длиной 2 короче прямого ребра 10. По факту : " << heap.Get(1);

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф с объездом---\n" << show_graph(*shortcut);
        std::cout << "\n---Simple---\n" << show_array(simple);
        std::cout << "\n---Heap---\n" << show_array(heap);
    }
}

TEST_F(Algo_Fixture, dijkstra_double_weights){
    DynamicArray<double> simple = DijkstraSimple(*graph_double, 0);
    DynamicArray<double> heap = DijkstraHeap(*graph_double, 0);

    EXPECT_DOUBLE_EQ(simple.Get(2), 3.0) << "Ожидалось 2.5 + 0.5 = 3.0. По факту : " << simple.Get(2);
    EXPECT_DOUBLE_EQ(heap.Get(2), 3.0) << "Ожидалось 2.5 + 0.5 = 3.0. По факту : " << heap.Get(2);
    EXPECT_DOUBLE_EQ(heap.Get(1), 2.5) << "Ожидалось 2.5. По факту : " << heap.Get(1);

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф с весами double---\n" << show_graph(*graph_double);
        std::cout << "\n---Simple---\n" << show_array(simple);
        std::cout << "\n---Heap---\n" << show_array(heap);
    }
}

TEST_F(Algo_Fixture, dijkstra_errors){
    EXPECT_THROW(DijkstraSimple(*negative, 0), std::invalid_argument) << "Отрицательный вес должен бросать исключение в DijkstraSimple";
    EXPECT_THROW(DijkstraHeap(*negative, 0), std::invalid_argument) << "Отрицательный вес должен бросать исключение в DijkstraHeap";
    EXPECT_THROW(DijkstraSimple(*not_built, 0), std::invalid_argument) << "Несобранный граф должен бросать исключение в DijkstraSimple";
    EXPECT_THROW(DijkstraHeap(*not_built, 0), std::invalid_argument) << "Несобранный граф должен бросать исключение в DijkstraHeap";
    EXPECT_THROW(DijkstraSimple(*empty_graph, 0), std::invalid_argument) << "В пустом графе нет вершины 0";
    EXPECT_THROW(DijkstraHeap(*empty_graph, 0), std::invalid_argument) << "В пустом графе нет вершины 0";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Граф с отрицательным весом---\n" << show_graph(*negative);
        std::cout << "\n---Несобранный граф---\n" << show_graph(*not_built);
    }
}

class DijkstraBadSourceParamTest : public Algo_Fixture,
                                   public testing::WithParamInterface<int>{};

TEST_P(DijkstraBadSourceParamTest, bad_source_throws){
    int bad = GetParam();

    EXPECT_THROW(DijkstraSimple(*undirected, bad), std::invalid_argument) << "Ожидается std::invalid_argument при DijkstraSimple(" << bad << ")";
    EXPECT_THROW(DijkstraHeap(*undirected, bad), std::invalid_argument) << "Ожидается std::invalid_argument при DijkstraHeap(" << bad << ")";

    if (testing::Test::HasFailure()){
        std::cout << "\n---Неориентированный граф при проверке вершины " << bad << "---\n" << show_graph(*undirected);
    }
}

INSTANTIATE_TEST_SUITE_P(BadSources, DijkstraBadSourceParamTest, testing::Values(-100, -1, 5, 6, 1000));

class DijkstraCompareParamTest : public testing::Test,
                                 public testing::WithParamInterface<std::tuple<int, int, int, bool>>{};

TEST_P(DijkstraCompareParamTest, simple_equals_heap){
    auto [seed, n, m, directed] = GetParam();
    CSRGraph<long long> g = random_graph(seed, n, m, directed);
    int source = seed % n;

    DynamicArray<long long> simple = DijkstraSimple(g, source);
    DynamicArray<long long> heap = DijkstraHeap(g, source);

    EXPECT_EQ(to_vector(simple), to_vector(heap)) << "Две версии Дейкстры дали разные расстояния. seed=" << seed << " n=" << n << " m=" << m;

    if (!directed){
        DynamicArray<int> comp = ConnectedComponents(g);
        for (int v = 0; v < n; ++v){
            bool reachable = heap.Get(v) != std::numeric_limits<long long>::max();
            bool same = comp.Get(v) == comp.Get(source);
            EXPECT_EQ(reachable, same) << "Вершина " << v << " достижима только если она в одной компоненте с " << source;
        }
    }

    if (testing::Test::HasFailure()){
        std::cout << "\n---Случайный граф---\n" << show_graph(g);
        std::cout << "\n---Simple---\n" << show_array(simple);
        std::cout << "\n---Heap---\n" << show_array(heap);
    }
}

INSTANTIATE_TEST_SUITE_P(RandomGraphs, DijkstraCompareParamTest, testing::Values(
    std::make_tuple(1, 1, 0, false),
    std::make_tuple(2, 10, 5, false),
    std::make_tuple(3, 10, 30, true),
    std::make_tuple(4, 50, 40, false),
    std::make_tuple(5, 50, 200, true),
    std::make_tuple(6, 200, 600, false),
    std::make_tuple(7, 200, 1000, true),
    std::make_tuple(8, 1000, 5000, false)
));
