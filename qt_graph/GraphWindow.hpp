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
class QPushButton;
class QSlider;
class QTableWidget;
class QTimer;

struct Edge{
    int from;
    int to;
    int weight;
};

struct Step{
    int v = -1;
    int u = -1;
    bool relax = false;
    int d = 0;
    int head = 0;
    int tail = 0;
    std::vector<int> values;
    std::vector<int> extra;
    std::vector<int> extra_dist;
};

enum class Device{
    Computer,
    Laptop,
    Server,
    Router,
    Switch,
    Phone,
    Printer,
    Camera
};

enum class VertexState{
    None,
    Waiting,
    Done
};

class GraphView : public QWidget{
public:
    explicit GraphView(QWidget* parent = nullptr);

    void set_graph(int vertex_count, bool directed, const std::vector<Edge>& edges);
    void set_components(const std::vector<int>& component);
    void set_path(const std::vector<int>& path);
    void set_names(const std::vector<QString>& names);
    void set_devices(const std::vector<Device>& devices);
    void set_step(const std::vector<VertexState>& states, int current, int checked, bool relax);
    void clear_result();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int vertex_count = 0;
    bool directed = false;
    std::vector<Edge> edges;
    std::vector<int> component;
    std::vector<int> path;
    std::vector<QString> names;
    std::vector<Device> devices;
    double name_width = 0;
    std::vector<VertexState> states;
    int current = -1;
    int checked = -1;
    bool relax = false;

    bool show_icons() const;
    double label_width(int v) const;
    double edge_gap(int v, const QPointF& direction) const;
    QPointF position(int v) const;
    bool on_path(int from, int to) const;
    bool on_step(int from, int to) const;
    bool moves(int from, int to) const;
    void draw_arrow(QPainter& p, const QPointF& tip, const QPointF& direction, double size) const;
    QColor vertex_color(int v) const;
    void draw_name(QPainter& p, int v) const;
    QString label_text(int v) const;
};

class GraphWindow : public QMainWindow{
public:
    explicit GraphWindow(QWidget* parent = nullptr);

private:
    int vertex_count = 0;
    bool directed = false;
    std::vector<Edge> edges;
    std::vector<QString> names;
    std::vector<Device> devices;
    CSRGraph<int> graph;

    std::vector<Step> steps;
    int step_algorithm = 0;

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

    QSpinBox* name_vertex = nullptr;
    QLineEdit* name_text = nullptr;
    QComboBox* device_type = nullptr;
    QComboBox* new_device = nullptr;

    QWidget* step_panel = nullptr;
    QSlider* step_slider = nullptr;
    QLabel* step_label = nullptr;
    QPushButton* step_play = nullptr;
    QSpinBox* step_delay = nullptr;
    QTableWidget* step_table = nullptr;
    QTimer* step_timer = nullptr;

    QLineEdit* bench_sizes = nullptr;
    QSpinBox* bench_extra = nullptr;
    QSpinBox* bench_repeats = nullptr;

    void build_ui();
    QWidget* build_graph_panel();
    QWidget* build_algorithm_panel();
    QWidget* build_step_panel();

    void generate_graph();
    void new_empty_graph();
    void load_example();
    void add_edge();
    void remove_last_edge();
    void rebuild();
    void fill_devices(QComboBox* box) const;
    void add_device(Device device);
    void save_device();
    void show_device(int v);
    QString vertex_text(int v) const;

    void run_algorithm();
    void run_components();
    void run_dijkstra(bool with_heap);
    void compare_on_graph();

    void start_steps();
    void record_components();
    void record_simple(int start);
    void record_heap(int start);
    void close_steps();
    void toggle_play();
    void show_step(int index);
    void fill_table(const Step& step);
    void set_row(int row, const QString& title, const std::vector<QString>& cells);
    void mark_cell(int row, int column, const QColor& color);
    std::vector<VertexState> step_states(const Step& step) const;

    void benchmark_to_csv();
    void show_plot();

    void show_graph();
    void print(const QString& text);
    void print_error(const QString& text);
    std::vector<int> restore_path(const DynamicArray<int>& dist, int from, int to) const;
};
