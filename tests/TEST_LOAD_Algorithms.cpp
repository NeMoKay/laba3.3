#include "Fixtures.hpp"
#include <chrono>

inline CSRGraph<int> connected_graph(int n, int extra, int seed){
    std::mt19937 rng(seed);
    CSRGraph<int> g(n, false);
    for (int v = 1; v < n; ++v){
        g.AddEdge(rng() % v, v, 1 + rng() % 100);
    }
    for (int k = 0; k < extra; ++k){
        g.AddEdge(rng() % n, rng() % n, 1 + rng() % 100);
    }
    g.Build();
    return g;
}

template <typename Func>
inline double measure_ms(Func func, int repeats){
    auto start = std::chrono::high_resolution_clock::now();
    for (int r = 0; r < repeats; ++r){
        func();
    }
    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count() / repeats;
}

TEST(LoadTestAlgorithms, CompareDijkstraOnRandomGraph){
    const int n = 5000;
    CSRGraph<int> g = connected_graph(n, 2 * n, 42);

    DynamicArray<int> simple;
    DynamicArray<int> heap;
    double time_simple = measure_ms([&](){
        simple = DijkstraSimple(g, 0);
    }, 3);
    double time_heap = measure_ms([&](){
        heap = DijkstraHeap(g, 0);
    }, 3);

    EXPECT_EQ(to_vector(simple), to_vector(heap)) << "Обе версии Дейкстры должны дать одинаковые расстояния";

    std::cout << "\n--- Дейкстра на случайном графе: " << n << " вершин, " << g.EdgeCount() << " рёбер ---\n";
    std::cout << "DijkstraSimple (O(V^2 + E)):       " << time_simple << " ms\n";
    std::cout << "DijkstraHeap   (O((V + E) log V)): " << time_heap << " ms\n";
}

TEST(LoadTestAlgorithms, ComponentsOnSplitMap){
    const int parts = 10;
    const int part_size = 1000;
    CSRGraph<int> g(parts * part_size, false);
    for (int p = 0; p < parts; ++p){
        for (int v = 1; v < part_size; ++v){
            g.AddEdge(p * part_size + v - 1, p * part_size + v, 1);
        }
    }
    g.Build();

    DynamicArray<int> comp;
    double time_comp = measure_ms([&](){
        comp = ConnectedComponents(g);
    }, 3);

    EXPECT_EQ(CountComponents(comp), parts) << "Ожидалось " << parts << " компонент. По факту : " << CountComponents(comp);

    std::cout << "\n--- Компоненты связности: " << parts * part_size << " вершин, " << parts << " компонент ---\n";
    std::cout << "ConnectedComponents (O(V + E)): " << time_comp << " ms\n";
}

TEST(LoadTestAlgorithms, ExportBenchmarkForPlot){
    std::vector<int> sizes = {100, 500, 1000, 2000, 5000, 10000};
    std::ofstream csv("benchmark.csv");
    csv << "N,E,Simple_ms,Heap_ms,Components_ms\n";

    std::cout << "\n--- Замеры зависимости времени от N (запись в benchmark.csv) ---\n";
    for (int n : sizes){
        CSRGraph<int> g = connected_graph(n, 2 * n, n);

        DynamicArray<int> simple;
        DynamicArray<int> heap;
        DynamicArray<int> comp;
        double time_simple = measure_ms([&](){
            simple = DijkstraSimple(g, 0);
        }, 3);
        double time_heap = measure_ms([&](){
            heap = DijkstraHeap(g, 0);
        }, 3);
        double time_comp = measure_ms([&](){
            comp = ConnectedComponents(g);
        }, 3);

        EXPECT_EQ(to_vector(simple), to_vector(heap)) << "Разные расстояния при N = " << n;
        EXPECT_EQ(CountComponents(comp), 1) << "Случайный граф должен быть связным при N = " << n;

        csv << n << "," << g.EdgeCount() << "," << time_simple << "," << time_heap << "," << time_comp << "\n";

        std::cout << "N = " << n << " | E = " << g.EdgeCount()
                  << " | Simple: " << time_simple << " ms"
                  << " | Heap: " << time_heap << " ms"
                  << " | Components: " << time_comp << " ms\n";
    }
    csv.close();
}
