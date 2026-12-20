#pragma once

#include <QMainWindow>
#include <QWidget>
#include <QString>
#include <vector>
#include "csrgraph.hpp"

class QSpinBox;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;

struct Edge{
    int from;
    int to;
    int weight;
};

class GraphView : public QWidget{
public:
    explicit GraphView(QWidget* parent = nullptr);

    void set_graph(int vertex_count, bool directed, const std::vector<Edge>& edges);
    void set_components(const std::vector<int>& component);
    void set_path(const std::vector<int>& path);
    void clear_result();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int vertex_count = 0;
    bool directed = false;
    std::vector<Edge> edges;
    std::vector<int> component;
    std::vector<int> path;

    QPointF position(int v) const;
    bool on_path(int from, int to) const;
};

class GraphWindow : public QMainWindow{
public:
    explicit GraphWindow(QWidget* parent = nullptr);

private:
    int vertex_count = 0;
    bool directed = false;
    std::vector<Edge> edges;
    CSRGraph<int> graph;

    GraphView* view = nullptr;
    QPlainTextEdit* output = nullptr;
    QLabel* graph_info = nullptr;
    QLabel* time_label = nullptr;

    QSpinBox* gen_vertices = nullptr;
    QSpinBox* gen_extra = nullptr;
    QSpinBox* gen_max_weight = nullptr;
    QSpinBox* gen_seed = nullptr;
    QCheckBox* directed_box = nullptr;

    QSpinBox* new_vertices = nullptr;
    QSpinBox* edge_from = nullptr;
    QSpinBox* edge_to = nullptr;
    QSpinBox* edge_weight = nullptr;

    QComboBox* algorithm = nullptr;
    QSpinBox* source = nullptr;
    QSpinBox* target = nullptr;

    QLineEdit* bench_sizes = nullptr;
    QSpinBox* bench_extra = nullptr;
    QSpinBox* bench_repeats = nullptr;

    void build_ui();
    QWidget* build_graph_panel();
    QWidget* build_algorithm_panel();

    void generate_graph();
    void new_empty_graph();
    void add_edge();
    void remove_last_edge();
    void rebuild();

    void run_algorithm();
    void run_components();
    void run_dijkstra(bool with_heap);
    void compare_on_graph();
    void benchmark_to_csv();
    void show_plot();

    void show_graph();
    void print(const QString& text);
    void print_error(const QString& text);
    std::vector<int> restore_path(const DynamicArray<int>& dist, int from, int to) const;
};
