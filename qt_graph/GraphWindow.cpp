#include "GraphWindow.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <random>

#include "algorithms/components.hpp"
#include "algorithms/dijkstra_simple.hpp"
#include "algorithms/dijkstra_heap.hpp"

namespace{

const int INF = std::numeric_limits<int>::max();
const int MAX_DRAW_VERTICES = 60;
const int MAX_PRINT_LINES = 200;
const double VERTEX_RADIUS = 14.0;

std::vector<Edge> connected_graph(int n, int extra, int max_weight, int seed){
    std::mt19937 rng(seed);
    std::vector<Edge> edges;
    for (int v = 1; v < n; ++v){
        int from = rng() % v;
        int weight = 1 + rng() % max_weight;
        edges.push_back({from, v, weight});
    }
    if (n > 0){
        for (int k = 0; k < extra; ++k){
            int from = rng() % n;
            int to = rng() % n;
            int weight = 1 + rng() % max_weight;
            edges.push_back({from, to, weight});
        }
    }
    return edges;
}

CSRGraph<int> make_graph(int n, bool directed, const std::vector<Edge>& edges){
    CSRGraph<int> g(n, directed);
    for (const Edge& r : edges){
        g.AddEdge(r.from, r.to, r.weight);
    }
    g.Build();
    return g;
}

template <typename Func>
double measure_ms(Func func, int repeats){
    auto start = std::chrono::high_resolution_clock::now();
    for (int r = 0; r < repeats; ++r){
        func();
    }
    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count() / repeats;
}

QString ms_text(double ms){
    return QString::number(ms, 'f', 4) + " мс";
}

QString dist_text(int d){
    if (d == INF){
        return "недостижима";
    }
    return QString::number(d);
}

QColor component_color(int c){
    static const QColor colors[] = {
        QColor(93, 202, 165), QColor(127, 119, 221), QColor(240, 153, 123),
        QColor(133, 183, 235), QColor(239, 159, 39), QColor(237, 147, 177),
        QColor(151, 196, 89), QColor(226, 75, 74), QColor(179, 179, 179),
        QColor(55, 138, 221)
    };
    return colors[c % 10];
}

}

GraphView::GraphView(QWidget* parent) : QWidget(parent){
    setMinimumSize(420, 360);
}

void GraphView::set_graph(int count, bool is_directed, const std::vector<Edge>& graph_edges){
    vertex_count = count;
    directed = is_directed;
    edges = graph_edges;
    clear_result();
}

void GraphView::set_components(const std::vector<int>& comp){
    component = comp;
    update();
}

void GraphView::set_path(const std::vector<int>& p){
    path = p;
    update();
}

void GraphView::clear_result(){
    component.clear();
    path.clear();
    update();
}

QPointF GraphView::position(int v) const{
    double cx = width() / 2.0;
    double cy = height() / 2.0;
    double radius = std::min(width(), height()) / 2.0 - 40.0;
    double angle = 2.0 * M_PI * v / vertex_count - M_PI / 2.0;
    return QPointF(cx + radius * std::cos(angle), cy + radius * std::sin(angle));
}

bool GraphView::on_path(int from, int to) const{
    for (size_t i = 0; i + 1 < path.size(); ++i){
        if (path[i] == from && path[i + 1] == to){
            return true;
        }
        if (!directed && path[i] == to && path[i + 1] == from){
            return true;
        }
    }
    return false;
}

void GraphView::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), palette().base());

    if (vertex_count == 0){
        p.setPen(palette().text().color());
        p.drawText(rect(), Qt::AlignCenter, "Граф пуст.\nСгенерируйте граф или создайте пустой и добавьте рёбра.");
        return;
    }
    if (vertex_count > MAX_DRAW_VERTICES){
        p.setPen(palette().text().color());
        p.drawText(rect(), Qt::AlignCenter, "Вершин: " + QString::number(vertex_count) + "\nРисунок строится для графов до " + QString::number(MAX_DRAW_VERTICES) + " вершин.\nИсходные данные и результат — в выводе внизу.");
        return;
    }

    bool show_weights = vertex_count <= 30 && edges.size() <= 120;
    QColor edge_color = palette().text().color();
    edge_color.setAlpha(110);
    QColor path_color(239, 159, 39);

    for (const Edge& r : edges){
        bool highlighted = on_path(r.from, r.to);
        QPen pen(highlighted ? path_color : edge_color, highlighted ? 3.5 : 1.2);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);

        QPointF a = position(r.from);
        QPointF b = position(r.to);

        if (r.from == r.to){
            QPointF outward = a - QPointF(width() / 2.0, height() / 2.0);
            double out_len = std::max(1.0, std::hypot(outward.x(), outward.y()));
            QPointF out_unit = outward / out_len;
            QPointF center = a + out_unit * (VERTEX_RADIUS + 8.0);
            p.drawEllipse(center, 10.0, 10.0);
            if (show_weights){
                p.setPen(highlighted ? path_color : palette().text().color());
                p.drawText(center + out_unit * 18.0 - QPointF(4, -4), QString::number(r.weight));
            }
            continue;
        }

        QPointF d = b - a;
        double len = std::hypot(d.x(), d.y());
        if (len < 1.0){
            continue;
        }
        QPointF unit = d / len;
        QPointF start = a + unit * VERTEX_RADIUS;
        QPointF end = b - unit * VERTEX_RADIUS;
        p.drawLine(start, end);

        if (directed){
            QPointF normal(-unit.y(), unit.x());
            QPolygonF arrow;
            arrow << end << end - unit * 10.0 + normal * 5.0 << end - unit * 10.0 - normal * 5.0;
            p.setBrush(pen.color());
            p.drawPolygon(arrow);
        }

        if (show_weights){
            QPointF mid = (start + end) / 2.0;
            QPointF normal(-unit.y(), unit.x());
            p.setPen(highlighted ? path_color : palette().text().color());
            p.drawText(mid + normal * 9.0 - QPointF(6, -4), QString::number(r.weight));
        }
    }

    QFont font = p.font();
    font.setBold(true);
    p.setFont(font);

    for (int v = 0; v < vertex_count; ++v){
        QPointF c = position(v);
        QColor fill = palette().button().color();
        if (v < (int)component.size()){
            fill = component_color(component[v]);
        }
        bool in_path = std::find(path.begin(), path.end(), v) != path.end();
        p.setPen(QPen(in_path ? path_color : palette().text().color(), in_path ? 3.0 : 1.0));
        p.setBrush(fill);
        p.drawEllipse(c, VERTEX_RADIUS, VERTEX_RADIUS);
        p.setPen(v < (int)component.size() ? QColor(30, 30, 30) : palette().text().color());
        p.drawText(QRectF(c.x() - VERTEX_RADIUS, c.y() - VERTEX_RADIUS, 2 * VERTEX_RADIUS, 2 * VERTEX_RADIUS), Qt::AlignCenter, QString::number(v));
    }
}

GraphWindow::GraphWindow(QWidget* parent) : QMainWindow(parent), graph(0, false){
    setWindowTitle("Алгоритмы на графах");
    build_ui();
    print("Взвешенный граф: вершины пронумерованы с 0, у каждого ребра есть вес.");
    print("Выберите алгоритм справа и нажмите «Запустить». Исходные данные — кнопка «Показать исходные данные».");
    generate_graph();
}

void GraphWindow::build_ui(){
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    view = new GraphView;

    output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setFont(mono);
    output->setMaximumBlockCount(20000);

    auto* panes = new QSplitter(Qt::Horizontal);
    panes->addWidget(build_graph_panel());
    panes->addWidget(view);
    panes->addWidget(build_algorithm_panel());
    panes->setStretchFactor(1, 1);
    panes->setSizes({280, 700, 300});

    auto* vertical = new QSplitter(Qt::Vertical);
    vertical->addWidget(panes);
    vertical->addWidget(output);
    vertical->setStretchFactor(0, 3);
    vertical->setStretchFactor(1, 1);
    vertical->setSizes({560, 240});

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(8, 8, 8, 8);
    root->addWidget(vertical);
    setCentralWidget(central);
}

QWidget* GraphWindow::build_graph_panel(){
    auto* panel = new QWidget;
    auto* layout = new QVBoxLayout(panel);

    graph_info = new QLabel;
    QFont info_font = graph_info->font();
    info_font.setBold(true);
    graph_info->setFont(info_font);
    graph_info->setWordWrap(true);
    layout->addWidget(graph_info);

    directed_box = new QCheckBox("Ориентированный граф");
    layout->addWidget(directed_box);

    auto* gen_group = new QGroupBox("Автоматический ввод");
    auto* gen_form = new QFormLayout(gen_group);

    gen_vertices = new QSpinBox;
    gen_vertices->setRange(1, 100000);
    gen_vertices->setValue(12);
    gen_form->addRow("Вершин N:", gen_vertices);

    gen_extra = new QSpinBox;
    gen_extra->setRange(0, 1000000);
    gen_extra->setValue(8);
    gen_form->addRow("Доп. рёбер:", gen_extra);

    gen_max_weight = new QSpinBox;
    gen_max_weight->setRange(1, 100000);
    gen_max_weight->setValue(20);
    gen_form->addRow("Макс. вес:", gen_max_weight);

    gen_seed = new QSpinBox;
    gen_seed->setRange(0, 1000000);
    gen_seed->setValue(1);
    gen_form->addRow("Seed:", gen_seed);

    auto* gen_button = new QPushButton("Сгенерировать");
    connect(gen_button, &QPushButton::clicked, this, [this]{
        generate_graph();
    });
    gen_form->addRow(gen_button);
    layout->addWidget(gen_group);

    auto* manual_group = new QGroupBox("Ручной ввод");
    auto* manual_form = new QFormLayout(manual_group);

    new_vertices = new QSpinBox;
    new_vertices->setRange(0, 1000);
    new_vertices->setValue(6);
    manual_form->addRow("Вершин:", new_vertices);

    auto* empty_button = new QPushButton("Новый пустой граф");
    connect(empty_button, &QPushButton::clicked, this, [this]{
        new_empty_graph();
    });
    manual_form->addRow(empty_button);

    edge_from = new QSpinBox;
    manual_form->addRow("Из вершины:", edge_from);

    edge_to = new QSpinBox;
    manual_form->addRow("В вершину:", edge_to);

    edge_weight = new QSpinBox;
    edge_weight->setRange(-1000, 100000);
    edge_weight->setValue(5);
    manual_form->addRow("Вес:", edge_weight);

    auto* add_button = new QPushButton("Добавить ребро");
    connect(add_button, &QPushButton::clicked, this, [this]{
        add_edge();
    });
    manual_form->addRow(add_button);

    auto* remove_button = new QPushButton("Удалить последнее ребро");
    connect(remove_button, &QPushButton::clicked, this, [this]{
        remove_last_edge();
    });
    manual_form->addRow(remove_button);
    layout->addWidget(manual_group);

    auto* show_button = new QPushButton("Показать исходные данные");
    connect(show_button, &QPushButton::clicked, this, [this]{
        show_graph();
    });
    layout->addWidget(show_button);

    auto* clear_button = new QPushButton("Очистить вывод");
    connect(clear_button, &QPushButton::clicked, this, [this]{
        output->clear();
    });
    layout->addWidget(clear_button);

    layout->addStretch(1);
    return panel;
}

QWidget* GraphWindow::build_algorithm_panel(){
    auto* panel = new QWidget;
    auto* layout = new QVBoxLayout(panel);

    auto* algo_group = new QGroupBox("Алгоритм");
    auto* algo_form = new QFormLayout(algo_group);

    algorithm = new QComboBox;
    algorithm->addItem("Компоненты связности — O(V + E)");
    algorithm->addItem("Дейкстра простая — O(V² + E)");
    algorithm->addItem("Дейкстра с кучей — O((V + E) log V)");
    algorithm->setCurrentIndex(2);
    algo_form->addRow(algorithm);

    source = new QSpinBox;
    algo_form->addRow("Откуда:", source);

    target = new QSpinBox;
    algo_form->addRow("Куда (путь):", target);

    auto* run_button = new QPushButton("Запустить");
    connect(run_button, &QPushButton::clicked, this, [this]{
        run_algorithm();
    });
    algo_form->addRow(run_button);

    time_label = new QLabel("Время: —");
    algo_form->addRow(time_label);
    layout->addWidget(algo_group);

    auto* compare_group = new QGroupBox("Сравнение алгоритмов");
    auto* compare_form = new QFormLayout(compare_group);

    bench_repeats = new QSpinBox;
    bench_repeats->setRange(1, 1000);
    bench_repeats->setValue(3);
    compare_form->addRow("Повторов:", bench_repeats);

    auto* compare_button = new QPushButton("Сравнить на текущем графе");
    connect(compare_button, &QPushButton::clicked, this, [this]{
        compare_on_graph();
    });
    compare_form->addRow(compare_button);

    bench_sizes = new QLineEdit("100,500,1000,2000,5000,10000");
    compare_form->addRow("Размеры N:", bench_sizes);

    bench_extra = new QSpinBox;
    bench_extra->setRange(0, 50);
    bench_extra->setValue(2);
    compare_form->addRow("Доп. рёбер на вершину:", bench_extra);

    auto* bench_button = new QPushButton("Замер по N → benchmark.csv");
    connect(bench_button, &QPushButton::clicked, this, [this]{
        benchmark_to_csv();
    });
    compare_form->addRow(bench_button);

    auto* plot_button = new QPushButton("Построить график");
    connect(plot_button, &QPushButton::clicked, this, [this]{
        show_plot();
    });
    compare_form->addRow(plot_button);
    layout->addWidget(compare_group);

    layout->addStretch(1);
    return panel;
}

void GraphWindow::generate_graph(){
    vertex_count = gen_vertices->value();
    directed = directed_box->isChecked();
    edges = connected_graph(vertex_count, gen_extra->value(), gen_max_weight->value(), gen_seed->value());
    rebuild();
    print("Сгенерирован граф: " + QString::number(vertex_count) + " вершин, " + QString::number(edges.size()) + " рёбер, seed " + QString::number(gen_seed->value()) + ".");
}

void GraphWindow::new_empty_graph(){
    vertex_count = new_vertices->value();
    directed = directed_box->isChecked();
    edges.clear();
    rebuild();
    print("Создан пустой граф на " + QString::number(vertex_count) + " вершин. Добавьте рёбра.");
}

void GraphWindow::add_edge(){
    if (vertex_count == 0){
        print_error("в графе нет вершин. Создайте пустой граф с нужным числом вершин.");
        return;
    }
    Edge r{edge_from->value(), edge_to->value(), edge_weight->value()};
    edges.push_back(r);
    rebuild();
    QString arrow = directed ? " → " : " — ";
    print("Добавлено ребро " + QString::number(r.from) + arrow + QString::number(r.to) + ", вес " + QString::number(r.weight) + ".");
    if (r.weight < 0){
        print("Внимание: отрицательный вес. Дейкстра на таком графе выдаст ошибку.");
    }
}

void GraphWindow::remove_last_edge(){
    if (edges.empty()){
        print_error("рёбер нет.");
        return;
    }
    edges.pop_back();
    rebuild();
    print("Последнее ребро удалено.");
}

void GraphWindow::rebuild(){
    graph = make_graph(vertex_count, directed, edges);

    int last = std::max(0, vertex_count - 1);
    edge_from->setRange(0, last);
    edge_to->setRange(0, last);
    source->setRange(0, last);
    target->setRange(0, last);
    target->setValue(last);

    view->set_graph(vertex_count, directed, edges);
    time_label->setText("Время: —");

    QString kind = directed ? "ориентированный" : "неориентированный";
    graph_info->setText("Граф: " + QString::number(vertex_count) + " вершин, " + QString::number(graph.EdgeCount()) + " рёбер, " + kind);
}

void GraphWindow::run_algorithm(){
    view->clear_result();
    try{
        int index = algorithm->currentIndex();
        if (index == 0){
            run_components();
        }
        else{
            run_dijkstra(index == 2);
        }
    }
    catch (const std::exception& e){
        print_error(e.what());
    }
}

void GraphWindow::run_components(){
    if (directed){
        print_error("компоненты связности ищутся только в неориентированном графе.");
        return;
    }
    DynamicArray<int> comp;
    double ms = measure_ms([&]{
        comp = ConnectedComponents(graph);
    }, 1);
    int count = CountComponents(comp);

    time_label->setText("Время: " + ms_text(ms));
    print("");
    print("--- Компоненты связности ---");
    print("Компонент: " + QString::number(count) + ", время: " + ms_text(ms));

    std::vector<std::vector<int>> groups(count);
    std::vector<int> colors;
    for (size_t v = 0; v < comp.GetSize(); ++v){
        groups[comp.Get(v)].push_back((int)v);
        colors.push_back(comp.Get(v));
    }
    int lines = 0;
    for (int c = 0; c < count && lines < MAX_PRINT_LINES; ++c){
        QString line = "Компонента " + QString::number(c) + " (" + QString::number(groups[c].size()) + " вершин):";
        for (size_t i = 0; i < groups[c].size() && i < 40; ++i){
            line += " " + QString::number(groups[c][i]);
        }
        if (groups[c].size() > 40){
            line += " ...";
        }
        print(line);
        lines++;
    }
    if (count > MAX_PRINT_LINES){
        print("... ещё " + QString::number(count - MAX_PRINT_LINES) + " компонент");
    }
    view->set_components(colors);
}

void GraphWindow::run_dijkstra(bool with_heap){
    if (vertex_count == 0){
        print_error("граф пуст.");
        return;
    }
    int s = source->value();
    int t = target->value();
    DynamicArray<int> dist;
    double ms = measure_ms([&]{
        if (with_heap){
            dist = DijkstraHeap(graph, s);
        }
        else{
            dist = DijkstraSimple(graph, s);
        }
    }, 1);

    QString name = with_heap ? "Дейкстра с кучей" : "Дейкстра простая";
    time_label->setText("Время: " + ms_text(ms));
    print("");
    print("--- " + name + " от вершины " + QString::number(s) + " ---");
    print("Время: " + ms_text(ms));

    int reachable = 0;
    for (int v = 0; v < vertex_count; ++v){
        if (dist.Get(v) != INF){
            reachable++;
        }
        if (v < MAX_PRINT_LINES){
            print("  до " + QString::number(v) + ": " + dist_text(dist.Get(v)));
        }
    }
    if (vertex_count > MAX_PRINT_LINES){
        print("  ... ещё " + QString::number(vertex_count - MAX_PRINT_LINES) + " вершин");
    }
    print("Достижимо вершин: " + QString::number(reachable) + " из " + QString::number(vertex_count));

    if (dist.Get(t) == INF){
        print("До вершины " + QString::number(t) + " пути нет.");
        return;
    }
    std::vector<int> path = restore_path(dist, s, t);
    QString line = "Кратчайший путь:";
    for (size_t i = 0; i < path.size(); ++i){
        line += (i == 0 ? " " : " → ") + QString::number(path[i]);
    }
    line += ", длина " + QString::number(dist.Get(t));
    print(line);
    view->set_path(path);
}

std::vector<int> GraphWindow::restore_path(const DynamicArray<int>& dist, int from, int to) const{
    std::vector<int> path;
    std::vector<bool> used(vertex_count, false);
    int cur = to;
    path.push_back(cur);
    used[cur] = true;

    while (cur != from){
        int prev = -1;
        for (int u = 0; u < vertex_count && prev == -1; ++u){
            if (used[u] || dist.Get(u) == INF){
                continue;
            }
            for (int i = graph.NeighborBegin(u); i < graph.NeighborEnd(u); ++i){
                if (graph.Target(i) == cur && dist.Get(u) + graph.Weight(i) == dist.Get(cur)){
                    prev = u;
                    break;
                }
            }
        }
        if (prev == -1){
            break;
        }
        cur = prev;
        used[cur] = true;
        path.push_back(cur);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

void GraphWindow::compare_on_graph(){
    if (vertex_count == 0){
        print_error("граф пуст.");
        return;
    }
    int repeats = bench_repeats->value();
    int s = source->value();
    try{
        DynamicArray<int> simple;
        DynamicArray<int> heap;
        double simple_ms = measure_ms([&]{
            simple = DijkstraSimple(graph, s);
        }, repeats);
        double heap_ms = measure_ms([&]{
            heap = DijkstraHeap(graph, s);
        }, repeats);

        bool same = true;
        for (int v = 0; v < vertex_count; ++v){
            if (simple.Get(v) != heap.Get(v)){
                same = false;
            }
        }

        print("");
        print("--- Сравнение на текущем графе: V = " + QString::number(vertex_count) + ", E = " + QString::number(graph.EdgeCount()) + ", повторов " + QString::number(repeats) + " ---");
        print("Дейкстра простая   O(V² + E)        : " + ms_text(simple_ms));
        print("Дейкстра с кучей   O((V + E) log V) : " + ms_text(heap_ms));
        if (!directed){
            DynamicArray<int> comp;
            double comp_ms = measure_ms([&]{
                comp = ConnectedComponents(graph);
            }, repeats);
            print("Компоненты связности O(V + E)       : " + ms_text(comp_ms));
        }
        print(QString("Расстояния двух Дейкстр совпадают: ") + (same ? "да" : "НЕТ"));
        if (heap_ms > 0 && simple_ms > 0){
            if (heap_ms < simple_ms){
                print("Куча быстрее в " + QString::number(simple_ms / heap_ms, 'f', 1) + " раз");
            }
            else{
                print("Простая быстрее в " + QString::number(heap_ms / simple_ms, 'f', 1) + " раз");
            }
        }
    }
    catch (const std::exception& e){
        print_error(e.what());
    }
}

void GraphWindow::benchmark_to_csv(){
    std::vector<int> sizes;
    for (const QString& part : bench_sizes->text().split(',', Qt::SkipEmptyParts)){
        bool ok = false;
        int n = part.trimmed().toInt(&ok);
        if (!ok || n <= 0){
            print_error("размеры N нужно ввести через запятую положительными числами, например 100,500,1000.");
            return;
        }
        sizes.push_back(n);
    }
    if (sizes.empty()){
        print_error("не указаны размеры N.");
        return;
    }

    int repeats = bench_repeats->value();
    int extra = bench_extra->value();
    std::ofstream csv("benchmark.csv");
    if (!csv.is_open()){
        print_error("не удалось открыть benchmark.csv для записи.");
        return;
    }
    csv << "N,E,Simple_ms,Heap_ms,Components_ms\n";

    print("");
    print("--- Замер по N: доп. рёбер " + QString::number(extra) + "N, повторов " + QString::number(repeats) + " ---");
    print("      N        E     Simple, мс       Heap, мс  Components, мс");

    for (int n : sizes){
        CSRGraph<int> g = make_graph(n, false, connected_graph(n, extra * n, 100, n));
        DynamicArray<int> simple;
        DynamicArray<int> heap;
        DynamicArray<int> comp;
        double simple_ms = measure_ms([&]{
            simple = DijkstraSimple(g, 0);
        }, repeats);
        double heap_ms = measure_ms([&]{
            heap = DijkstraHeap(g, 0);
        }, repeats);
        double comp_ms = measure_ms([&]{
            comp = ConnectedComponents(g);
        }, repeats);

        csv << n << "," << g.EdgeCount() << "," << simple_ms << "," << heap_ms << "," << comp_ms << "\n";
        print(QString("%1 %2 %3 %4 %5")
                  .arg(n, 7)
                  .arg(g.EdgeCount(), 8)
                  .arg(simple_ms, 14, 'f', 4)
                  .arg(heap_ms, 14, 'f', 4)
                  .arg(comp_ms, 15, 'f', 4));
        QApplication::processEvents();
    }
    csv.close();
    print("Записано в " + QDir::current().absoluteFilePath("benchmark.csv"));
}

void GraphWindow::show_plot(){
    if (!QFileInfo::exists("benchmark.csv")){
        print_error("нет benchmark.csv. Сначала сделайте замер по N.");
        return;
    }
    bool started = QProcess::startDetached("python3", {"scripts/plot.py"}, QDir::currentPath());
    if (!started){
        print_error("не удалось запустить python3 scripts/plot.py.");
        return;
    }
    print("Открываю график по benchmark.csv.");
}

void GraphWindow::show_graph(){
    print("");
    print("--- Исходные данные ---");
    QString kind = directed ? "ориентированный" : "неориентированный";
    print("Вершин: " + QString::number(vertex_count) + ", рёбер: " + QString::number(graph.EdgeCount()) + ", граф " + kind);

    QString arrow = directed ? " → " : " — ";
    for (size_t i = 0; i < edges.size() && (int)i < MAX_PRINT_LINES; ++i){
        print("  " + QString::number(edges[i].from) + arrow + QString::number(edges[i].to) + "  вес " + QString::number(edges[i].weight));
    }
    if ((int)edges.size() > MAX_PRINT_LINES){
        print("  ... ещё " + QString::number(edges.size() - MAX_PRINT_LINES) + " рёбер");
    }

    if (vertex_count == 0 || vertex_count > 50){
        return;
    }
    int total = graph.NeighborEnd(vertex_count - 1);
    QString offsets = "offsets: ";
    for (int v = 0; v < vertex_count; ++v){
        offsets += QString::number(graph.NeighborBegin(v)) + " ";
    }
    offsets += QString::number(total);
    QString targets = "targets: ";
    QString weights = "weights: ";
    for (int i = 0; i < total; ++i){
        targets += QString::number(graph.Target(i)) + " ";
        weights += QString::number(graph.Weight(i)) + " ";
    }
    print("Хранение в CSR:");
    print("  " + offsets);
    print("  " + targets);
    print("  " + weights);
}

void GraphWindow::print(const QString& text){
    output->appendPlainText(text);
}

void GraphWindow::print_error(const QString& text){
    output->appendPlainText("Ошибка: " + text);
}
