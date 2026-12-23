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
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <queue>
#include <random>

#include "algorithms/components.hpp"
#include "algorithms/dijkstra_simple.hpp"
#include "algorithms/dijkstra_heap.hpp"

namespace{

const int INF = std::numeric_limits<int>::max();
const int MAX_DRAW_VERTICES = 60;
const int MAX_PRINT_LINES = 200;
const double SMALL_RADIUS = 14.0;
const double ICON_SIZE = 46.0;
const double ICON_GAP = 28.0;
const double LABEL_TOP = 26.0;
const double LABEL_BOTTOM = 44.0;
const int MAX_ICON_VERTICES = 20;
const int DEVICE_COUNT = 8;
const int MAX_NAME_LENGTH = 20;

const QColor CURRENT_COLOR(239, 159, 39);
const QColor CHECKED_COLOR(55, 138, 221);
const QColor DONE_COLOR(93, 202, 165);
const QColor WAITING_COLOR(250, 212, 130);
const QColor DARK_TEXT(30, 30, 30);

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
    return QString::number(d) + " мс";
}

QString cell_text(int d){
    if (d == INF){
        return "∞";
    }
    return QString::number(d);
}

void check_weight(int weight){
    if (weight < 0){
        throw std::invalid_argument("Отрицательный вес ребра");
    }
}

QString device_title(Device device){
    static const QString titles[] = {
        "ПК", "Ноутбук", "Сервер", "Роутер",
        "Коммутатор", "Телефон", "Принтер", "Камера"
    };
    return titles[(int)device];
}

void draw_block(QPainter& p, const QRectF& rect, double radius, const QColor& color){
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawRoundedRect(rect, radius, radius);
}

void draw_dot(QPainter& p, double x, double y, double radius, const QColor& color){
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(QPointF(x, y), radius, radius);
}

void draw_bar(QPainter& p, const QPointF& from, const QPointF& to, double width, const QColor& color){
    p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(from, to);
}

void draw_shape(QPainter& p, const QPolygonF& shape, const QColor& color){
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(shape);
}

void draw_device(QPainter& p, Device device, const QRectF& box, const QColor& body){
    const QColor dark(26, 31, 39);
    const QColor paper(228, 232, 238);
    const QColor shade = body.darker(135);

    p.save();
    p.translate(box.topLeft());
    p.scale(box.width() / 48.0, box.height() / 48.0);

    switch (device){
        case Device::Computer:
            draw_shape(p, QPolygonF() << QPointF(20, 32) << QPointF(28, 32) << QPointF(30, 41) << QPointF(18, 41), shade);
            draw_block(p, QRectF(12, 40, 24, 3.5), 1.7, body);
            draw_block(p, QRectF(3, 5, 42, 29), 3, body);
            draw_block(p, QRectF(6, 8, 36, 21), 1, dark);
            draw_dot(p, 24, 31.5, 1, dark);
            break;
        case Device::Laptop:
            draw_block(p, QRectF(8, 8, 32, 24), 2.5, body);
            draw_block(p, QRectF(11, 11, 26, 18), 1, dark);
            draw_shape(p, QPolygonF() << QPointF(8, 33) << QPointF(40, 33) << QPointF(46, 40) << QPointF(2, 40), body);
            draw_shape(p, QPolygonF() << QPointF(11, 34.5) << QPointF(37, 34.5) << QPointF(39, 37) << QPointF(9, 37), dark);
            draw_block(p, QRectF(2, 39.5, 44, 2.5), 1.2, shade);
            break;
        case Device::Server:
            draw_block(p, QRectF(11, 2, 26, 43), 2.5, body);
            for (int i = 0; i < 3; ++i){
                draw_block(p, QRectF(14, 6 + i * 8, 20, 6), 1, dark);
                draw_bar(p, QPointF(17, 9 + i * 8), QPointF(24, 9 + i * 8), 1.4, shade);
                draw_dot(p, 30.5, 9 + i * 8, 1.4, body);
            }
            for (int i = 0; i < 4; ++i){
                draw_bar(p, QPointF(17, 32 + i * 3), QPointF(31, 32 + i * 3), 1.3, shade);
            }
            break;
        case Device::Router:
            draw_bar(p, QPointF(11, 28), QPointF(7, 9), 3.2, shade);
            draw_bar(p, QPointF(37, 28), QPointF(41, 9), 3.2, shade);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(body, 2.6, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(QRectF(14, 11, 20, 20), 45 * 16, 90 * 16);
            p.drawArc(QRectF(18.5, 16, 11, 11), 45 * 16, 90 * 16);
            draw_block(p, QRectF(3, 27, 42, 14), 4, body);
            draw_dot(p, 11, 34, 1.7, dark);
            draw_dot(p, 17, 34, 1.7, dark);
            draw_dot(p, 23, 34, 1.7, dark);
            draw_bar(p, QPointF(31, 34), QPointF(38, 34), 2.2, dark);
            break;
        case Device::Switch:
            draw_block(p, QRectF(1, 15, 46, 19), 2.5, body);
            draw_block(p, QRectF(1, 31, 46, 3), 1.5, shade);
            for (int i = 0; i < 6; ++i){
                draw_block(p, QRectF(5 + i * 5.4, 18, 4.2, 4.6), 0.6, dark);
                draw_block(p, QRectF(5 + i * 5.4, 24.4, 4.2, 4.6), 0.6, dark);
            }
            draw_dot(p, 41.5, 20.3, 1.5, dark);
            draw_dot(p, 41.5, 26.7, 1.5, dark);
            break;
        case Device::Phone:
            draw_block(p, QRectF(13, 2, 22, 44), 4, body);
            draw_block(p, QRectF(15.5, 7, 17, 32), 1, dark);
            draw_bar(p, QPointF(22, 4.6), QPointF(26, 4.6), 1.2, dark);
            draw_dot(p, 24, 42.4, 1.6, dark);
            break;
        case Device::Printer:
            draw_block(p, QRectF(13, 3, 22, 16), 1, paper);
            draw_block(p, QRectF(3, 15, 42, 21), 3, body);
            draw_block(p, QRectF(9, 27, 30, 4), 1.5, dark);
            draw_dot(p, 39, 20.5, 1.6, dark);
            draw_block(p, QRectF(12, 29, 24, 16), 1, paper);
            draw_bar(p, QPointF(16, 35), QPointF(32, 35), 1.5, shade);
            draw_bar(p, QPointF(16, 39.5), QPointF(27, 39.5), 1.5, shade);
            break;
        case Device::Camera:
            draw_block(p, QRectF(3, 18, 5, 24), 1.5, shade);
            draw_bar(p, QPointF(8, 33), QPointF(19, 33), 4, shade);
            draw_bar(p, QPointF(19, 33), QPointF(22, 24), 4, shade);
            p.translate(26, 17);
            p.rotate(12);
            draw_block(p, QRectF(-18, -8, 34, 16), 3, body);
            draw_block(p, QRectF(-20, -11, 41, 5), 2, shade);
            draw_block(p, QRectF(11, -5.5, 8, 13), 2, dark);
            draw_dot(p, 15, 1, 2.2, body);
            break;
    }
    p.restore();
}

QColor idle_color(const QPalette& palette){
    if (palette.base().color().lightness() < 128){
        return QColor(186, 194, 206);
    }
    return QColor(112, 122, 138);
}

QIcon device_icon(Device device, const QColor& color){
    QPixmap image(96, 96);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    draw_device(p, device, QRectF(0, 0, 96, 96), color);
    return QIcon(image);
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

void GraphView::set_names(const std::vector<QString>& vertex_names){
    names = vertex_names;
    QFont bold = font();
    bold.setBold(true);
    name_width = 0;
    for (const QString& name : names){
        name_width = std::max(name_width, (double)QFontMetrics(bold).horizontalAdvance("00  " + name));
    }
    update();
}

void GraphView::set_devices(const std::vector<Device>& vertex_devices){
    devices = vertex_devices;
    update();
}

void GraphView::set_step(const std::vector<VertexState>& vertex_states, int current_vertex, int checked_vertex, bool relax_edge){
    states = vertex_states;
    current = current_vertex;
    checked = checked_vertex;
    relax = relax_edge;
    update();
}

void GraphView::clear_result(){
    component.clear();
    path.clear();
    states.clear();
    current = -1;
    checked = -1;
    relax = false;
    update();
}

bool GraphView::show_icons() const{
    return vertex_count <= MAX_ICON_VERTICES && (int)devices.size() == vertex_count;
}

double GraphView::label_width(int v) const{
    QFont bold = font();
    bold.setBold(true);
    return QFontMetrics(bold).horizontalAdvance(label_text(v)) + 6.0;
}

double GraphView::edge_gap(int v, const QPointF& direction) const{
    if (!show_icons()){
        return SMALL_RADIUS;
    }
    double dx = std::abs(direction.x());
    double dy = direction.y();
    if (dy > 0){
        double to_bottom = LABEL_BOTTOM / dy;
        if (dx * to_bottom <= label_width(v) / 2.0){
            return to_bottom;
        }
        double to_side = label_width(v) / 2.0 / dx;
        if (dy * to_side >= LABEL_TOP){
            return to_side;
        }
    }
    return ICON_GAP;
}

QPointF GraphView::position(int v) const{
    double cx = width() / 2.0;
    double cy = height() / 2.0;
    double radius_x = width() / 2.0 - 50.0 - name_width;
    double radius_y = height() / 2.0 - 50.0;
    if (show_icons()){
        cy = height() / 2.0 - 9.0;
        radius_x = width() / 2.0 - 12.0 - std::max(ICON_GAP, name_width / 2.0);
        radius_y = height() / 2.0 - 45.0;
    }
    double angle = 2.0 * M_PI * v / vertex_count - M_PI / 2.0;
    return QPointF(cx + radius_x * std::cos(angle), cy + radius_y * std::sin(angle));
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

bool GraphView::on_step(int from, int to) const{
    if (!relax){
        return false;
    }
    if (from == current && to == checked){
        return true;
    }
    return !directed && from == checked && to == current;
}

bool GraphView::moves(int from, int to) const{
    if (relax && component.empty() && from == current && to == checked){
        return true;
    }
    for (size_t i = 0; i + 1 < path.size(); ++i){
        if (path[i] == from && path[i + 1] == to){
            return true;
        }
    }
    return false;
}

void GraphView::draw_arrow(QPainter& p, const QPointF& tip, const QPointF& direction, double size) const{
    QPointF normal(-direction.y(), direction.x());
    QPointF base = tip - direction * size;
    QPolygonF arrow;
    arrow << tip << base + normal * (size / 2.0) << base - normal * (size / 2.0);
    p.drawPolygon(arrow);
}

QColor GraphView::vertex_color(int v) const{
    if (v < (int)component.size() && component[v] != -1){
        return component_color(component[v]);
    }
    if (v < (int)states.size() && states[v] == VertexState::Done){
        return DONE_COLOR;
    }
    if (v < (int)states.size() && states[v] == VertexState::Waiting){
        return WAITING_COLOR;
    }
    return QColor();
}

void GraphView::draw_name(QPainter& p, int v) const{
    QString text = label_text(v);
    if (text.isEmpty()){
        return;
    }
    QPointF c = position(v);
    if (show_icons()){
        double label = label_width(v);
        double left = std::max(2.0, std::min(c.x() - label / 2.0, width() - label - 2.0));
        QRectF place(left, c.y() + LABEL_TOP, label, LABEL_BOTTOM - LABEL_TOP - 2.0);
        p.fillRect(place, palette().base());
        p.setPen(palette().text().color());
        p.drawText(place, Qt::AlignCenter, text);
        return;
    }
    double dx = c.x() - width() / 2.0;
    double dy = c.y() - height() / 2.0;
    double gap = SMALL_RADIUS + 6.0;
    for (const Edge& r : edges){
        if (r.from == v && r.to == v){
            gap = SMALL_RADIUS + 36.0;
        }
    }
    double text_width = p.fontMetrics().horizontalAdvance(text) + 4.0;
    double text_height = p.fontMetrics().height();
    QRectF box(c.x() - text_width / 2.0, c.y() - text_height / 2.0, text_width, text_height);
    if (std::abs(dx) < std::abs(dy) * 0.3){
        box.moveTop(dy < 0 ? c.y() - gap - text_height : c.y() + gap);
    }
    else if (dx < 0){
        box.moveLeft(c.x() - gap - text_width);
    }
    else{
        box.moveLeft(c.x() + gap);
    }
    box.moveLeft(std::max(2.0, std::min(box.left(), width() - text_width - 2.0)));
    box.moveTop(std::max(2.0, std::min(box.top(), height() - text_height - 2.0)));
    p.setPen(palette().text().color());
    p.drawText(box, Qt::AlignCenter, text);
}

QString GraphView::label_text(int v) const{
    QString name = v < (int)names.size() ? names[v] : QString();
    if (!show_icons()){
        return name;
    }
    if (name.isEmpty()){
        return QString::number(v);
    }
    return QString::number(v) + "  " + name;
}

void GraphView::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), palette().base());

    if (vertex_count == 0){
        p.setPen(palette().text().color());
        p.drawText(rect(), Qt::AlignCenter, "Сеть пуста.\nДобавьте вершину слева или загрузите пример.");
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

    struct EdgeLabel{
        QRectF place;
        QString text;
        QColor color;
    };
    std::vector<EdgeLabel> labels;

    for (const Edge& r : edges){
        bool highlighted = on_path(r.from, r.to) || on_step(r.from, r.to);
        QColor highlight = on_step(r.from, r.to) ? CHECKED_COLOR : CURRENT_COLOR;
        QPen pen(highlighted ? highlight : edge_color, highlighted ? 3.5 : 1.2);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);

        QPointF a = position(r.from);
        QPointF b = position(r.to);

        if (r.from == r.to){
            QPointF outward = a - QPointF(width() / 2.0, height() / 2.0);
            double out_len = std::max(1.0, std::hypot(outward.x(), outward.y()));
            QPointF out_unit = outward / out_len;
            double loop_gap = SMALL_RADIUS + 8.0;
            if (show_icons()){
                out_unit = QPointF(0.8, -0.6);
                loop_gap = ICON_GAP + 2.0;
            }
            QPointF center = a + out_unit * loop_gap;
            p.drawEllipse(center, 10.0, 10.0);
            if (show_weights){
                p.setPen(highlighted ? highlight : palette().text().color());
                p.drawText(center + out_unit * 18.0 - QPointF(4, -4), QString::number(r.weight) + " мс");
            }
            continue;
        }

        QPointF d = b - a;
        double len = std::hypot(d.x(), d.y());
        if (len < 1.0){
            continue;
        }
        QPointF unit = d / len;
        double start_gap = edge_gap(r.from, unit);
        double end_gap = edge_gap(r.to, -unit);
        double shrink = std::min(1.0, len * 0.7 / (start_gap + end_gap));
        QPointF start = a + unit * start_gap * shrink;
        QPointF end = b - unit * end_gap * shrink;
        bool forward = moves(r.from, r.to);
        bool backward = !directed && moves(r.to, r.from);
        double arrow_size = forward || backward ? 18.0 : 10.0;
        double gap = forward || backward ? 3.0 : 0.0;
        QPointF line_start = backward ? start + unit * arrow_size : start;
        QPointF line_end = forward ? end - unit * arrow_size : end;
        p.drawLine(line_start, line_end);

        p.setPen(QPen(pen.color(), 1.0));
        p.setBrush(pen.color());
        if (directed || forward){
            draw_arrow(p, end - unit * gap, unit, arrow_size);
        }
        if (backward){
            draw_arrow(p, start + unit * gap, -unit, arrow_size);
        }

        if (show_weights){
            QPointF label = start + (end - start) * 0.4;
            QPointF normal(-unit.y(), unit.x());
            p.setPen(highlighted ? highlight : palette().text().color());
            QString text = QString::number(r.weight) + " мс";
            double text_width = p.fontMetrics().horizontalAdvance(text) + 6.0;
            double text_height = p.fontMetrics().height();
            QPointF middle = label;
            double line_length = std::hypot(end.x() - start.x(), end.y() - start.y());
            if (line_length < text_width + 40.0){
                middle = (start + end) / 2.0 + normal * (10.0 + std::abs(normal.x()) * text_width / 2.0);
            }
            QRectF place(middle.x() - text_width / 2.0, middle.y() - text_height / 2.0, text_width, text_height);
            labels.push_back({place, text, highlighted ? highlight : palette().text().color()});
        }
    }

    for (const EdgeLabel& label : labels){
        p.fillRect(label.place, palette().base());
        p.setPen(label.color);
        p.drawText(label.place, Qt::AlignCenter, label.text);
    }

    QFont font = p.font();
    font.setBold(true);
    p.setFont(font);

    for (int v = 0; v < vertex_count; ++v){
        QPointF c = position(v);
        QColor fill = vertex_color(v);
        bool active = v == current || std::find(path.begin(), path.end(), v) != path.end();

        if (show_icons()){
            QColor body = fill.isValid() ? fill : idle_color(palette());
            if (active){
                body = CURRENT_COLOR;
            }
            if (v == checked){
                body = CHECKED_COLOR;
            }
            draw_device(p, devices[v], QRectF(c.x() - ICON_SIZE / 2.0, c.y() - ICON_SIZE / 2.0, ICON_SIZE, ICON_SIZE), body);
            draw_name(p, v);
            continue;
        }

        bool colored = fill.isValid();
        QPen border(palette().text().color(), 1.0);
        if (active){
            border = QPen(CURRENT_COLOR, 4.0);
        }
        if (v == checked){
            border = QPen(CHECKED_COLOR, 4.0);
        }
        p.setPen(border);
        p.setBrush(colored ? fill : palette().button().color());
        p.drawEllipse(c, SMALL_RADIUS, SMALL_RADIUS);
        p.setPen(colored ? DARK_TEXT : palette().text().color());
        p.drawText(QRectF(c.x() - SMALL_RADIUS, c.y() - SMALL_RADIUS, 2 * SMALL_RADIUS, 2 * SMALL_RADIUS), Qt::AlignCenter, QString::number(v));
        draw_name(p, v);
    }
}

GraphWindow::GraphWindow(QWidget* parent) : QMainWindow(parent), graph(0, false){
    setWindowTitle("Компьютерная сеть");
    build_ui();
    print("Компьютерная сеть: вершины — устройства, рёбра — каналы связи, вес ребра — задержка в мс.");
    print("Готовая сеть — кнопка «Пример сети». Выберите алгоритм справа и нажмите «Запустить». Исходные данные — кнопка «Исходные данные».");
    load_example();
}

void GraphWindow::build_ui(){
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    view = new GraphView;

    output = new QPlainTextEdit;
    output->setReadOnly(true);
    output->setFont(mono);
    output->setMaximumBlockCount(20000);

    auto* center = new QWidget;
    auto* center_layout = new QVBoxLayout(center);
    center_layout->setContentsMargins(0, 0, 0, 0);
    center_layout->addWidget(view, 1);
    center_layout->addWidget(build_step_panel());

    auto* panes = new QSplitter(Qt::Horizontal);
    panes->addWidget(build_graph_panel());
    panes->addWidget(center);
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

    auto* example_button = new QPushButton("Пример сети");
    connect(example_button, &QPushButton::clicked, this, [this]{
        load_example();
    });
    layout->addWidget(example_button);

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
    gen_form->addRow("Макс. задержка:", gen_max_weight);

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
    auto* empty_button = new QPushButton("Новый граф");
    connect(empty_button, &QPushButton::clicked, this, [this]{
        new_empty_graph();
    });
    auto* empty_line = new QWidget;
    auto* empty_row = new QHBoxLayout(empty_line);
    empty_row->setContentsMargins(0, 0, 0, 0);
    empty_row->addWidget(new_vertices);
    empty_row->addWidget(empty_button, 1);
    empty_line->setFixedHeight(empty_button->sizeHint().height() + 4);
    manual_form->addRow("Вершин:", empty_line);

    new_device = new QComboBox;
    fill_devices(new_device);
    manual_form->addRow("Устройство:", new_device);

    auto* device_button = new QPushButton("Добавить вершину");
    connect(device_button, &QPushButton::clicked, this, [this]{
        add_device((Device)new_device->currentIndex());
    });
    manual_form->addRow(device_button);

    edge_from = new QSpinBox;
    manual_form->addRow("Из вершины:", edge_from);

    edge_to = new QSpinBox;
    manual_form->addRow("В вершину:", edge_to);

    edge_weight = new QSpinBox;
    edge_weight->setRange(-1000, 100000);
    edge_weight->setValue(5);
    manual_form->addRow("Задержка, мс:", edge_weight);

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

    auto* show_button = new QPushButton("Исходные данные");
    connect(show_button, &QPushButton::clicked, this, [this]{
        show_graph();
    });

    auto* output_row = new QHBoxLayout;
    output_row->addWidget(show_button);

    auto* clear_button = new QPushButton("Очистить вывод");
    connect(clear_button, &QPushButton::clicked, this, [this]{
        output->clear();
    });
    output_row->addWidget(clear_button);
    layout->addLayout(output_row);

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

    auto* steps_button = new QPushButton("По шагам");
    connect(steps_button, &QPushButton::clicked, this, [this]{
        start_steps();
    });
    algo_form->addRow(steps_button);

    time_label = new QLabel("Время работы алгоритма: —");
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

    auto* name_group = new QGroupBox("Устройство");
    auto* name_form = new QFormLayout(name_group);

    name_vertex = new QSpinBox;
    connect(name_vertex, &QSpinBox::valueChanged, this, [this](int v){
        show_device(v);
    });
    name_form->addRow("Вершина:", name_vertex);

    device_type = new QComboBox;
    fill_devices(device_type);
    name_form->addRow("Тип:", device_type);

    name_text = new QLineEdit;
    name_text->setMaxLength(MAX_NAME_LENGTH);
    connect(name_text, &QLineEdit::returnPressed, this, [this]{
        save_device();
    });
    name_form->addRow("Название:", name_text);

    auto* name_button = new QPushButton("Записать");
    connect(name_button, &QPushButton::clicked, this, [this]{
        save_device();
    });
    name_form->addRow(name_button);
    layout->addWidget(name_group);

    layout->addStretch(1);
    return panel;
}

QWidget* GraphWindow::build_step_panel(){
    step_panel = new QWidget;
    auto* layout = new QVBoxLayout(step_panel);
    layout->setContentsMargins(0, 4, 0, 0);

    auto* bar = new QHBoxLayout;

    auto* back_button = new QPushButton("◀");
    back_button->setToolTip("Шаг назад");
    connect(back_button, &QPushButton::clicked, this, [this]{
        step_slider->setValue(step_slider->value() - 1);
    });
    bar->addWidget(back_button);

    step_play = new QPushButton("Авто");
    connect(step_play, &QPushButton::clicked, this, [this]{
        toggle_play();
    });
    bar->addWidget(step_play);

    auto* next_button = new QPushButton("▶");
    next_button->setToolTip("Шаг вперёд");
    connect(next_button, &QPushButton::clicked, this, [this]{
        step_slider->setValue(step_slider->value() + 1);
    });
    bar->addWidget(next_button);

    step_slider = new QSlider(Qt::Horizontal);
    connect(step_slider, &QSlider::valueChanged, this, [this](int index){
        show_step(index);
    });
    bar->addWidget(step_slider, 1);

    step_delay = new QSpinBox;
    step_delay->setRange(20, 3000);
    step_delay->setSingleStep(100);
    step_delay->setValue(400);
    step_delay->setSuffix(" мс");
    step_delay->setToolTip("Пауза между шагами");
    connect(step_delay, &QSpinBox::valueChanged, this, [this](int delay){
        step_timer->setInterval(delay);
    });
    bar->addWidget(step_delay);

    auto* close_button = new QPushButton("Закрыть");
    connect(close_button, &QPushButton::clicked, this, [this]{
        close_steps();
    });
    bar->addWidget(close_button);
    layout->addLayout(bar);

    step_label = new QLabel;
    layout->addWidget(step_label);

    step_table = new QTableWidget;
    step_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    step_table->setSelectionMode(QAbstractItemView::NoSelection);
    step_table->setFocusPolicy(Qt::NoFocus);
    step_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    step_table->horizontalHeader()->setMinimumSectionSize(34);
    step_table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    step_table->verticalHeader()->setDefaultSectionSize(24);
    layout->addWidget(step_table);

    step_timer = new QTimer(this);
    step_timer->setInterval(step_delay->value());
    connect(step_timer, &QTimer::timeout, this, [this]{
        if (step_slider->value() == step_slider->maximum()){
            toggle_play();
            return;
        }
        step_slider->setValue(step_slider->value() + 1);
    });

    step_panel->hide();
    return step_panel;
}

void GraphWindow::generate_graph(){
    vertex_count = gen_vertices->value();
    directed = directed_box->isChecked();
    edges = connected_graph(vertex_count, gen_extra->value(), gen_max_weight->value(), gen_seed->value());
    names.assign(vertex_count, QString());
    devices.clear();
    std::mt19937 rng(gen_seed->value());
    for (int v = 0; v < vertex_count; ++v){
        devices.push_back((Device)(rng() % DEVICE_COUNT));
    }
    rebuild();
    target->setValue(vertex_count - 1);
    print("Сгенерирован граф: " + QString::number(vertex_count) + " вершин, " + QString::number(edges.size()) + " рёбер, seed " + QString::number(gen_seed->value()) + ".");
}

void GraphWindow::new_empty_graph(){
    vertex_count = new_vertices->value();
    directed = directed_box->isChecked();
    edges.clear();
    names.assign(vertex_count, QString());
    devices.assign(vertex_count, Device::Computer);
    rebuild();
    target->setValue(vertex_count - 1);
    print("Создан пустой граф на " + QString::number(vertex_count) + " вершин. Добавьте рёбра.");
}

void GraphWindow::load_example(){
    vertex_count = 8;
    directed = false;
    directed_box->setChecked(false);
    names = {"Ноутбук", "Роутер", "Коммутатор", "Сервер", "Принтер", "Телефон", "Камера", "Компьютер охраны"};
    devices = {
        Device::Laptop, Device::Router, Device::Switch, Device::Server,
        Device::Printer, Device::Phone, Device::Camera, Device::Computer
    };
    edges = {
        {0, 1, 5},
        {5, 1, 8},
        {1, 2, 2},
        {2, 3, 1},
        {1, 3, 10},
        {2, 4, 3},
        {6, 7, 4}
    };
    rebuild();
    source->setValue(0);
    target->setValue(3);
    print("Загружен пример сети: " + QString::number(vertex_count) + " устройств, " + QString::number(edges.size()) + " каналов.");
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
    print("Добавлено ребро " + vertex_text(r.from) + arrow + vertex_text(r.to) + ", задержка " + QString::number(r.weight) + " мс.");
    if (r.weight < 0){
        print("Внимание: отрицательная задержка. Дейкстра на таком графе выдаст ошибку.");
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

void GraphWindow::fill_devices(QComboBox* box) const{
    box->setIconSize(QSize(20, 20));
    for (int i = 0; i < DEVICE_COUNT; ++i){
        Device device = (Device)i;
        box->addItem(device_icon(device, idle_color(palette())), device_title(device));
    }
}

void GraphWindow::add_device(Device device){
    if (vertex_count == 0){
        directed = directed_box->isChecked();
    }
    QString title = device_title(device);
    QString name = title;
    int number = 2;
    while (std::find(names.begin(), names.end(), name) != names.end()){
        name = title + " " + QString::number(number);
        number++;
    }

    int v = vertex_count;
    vertex_count++;
    names.push_back(name);
    devices.push_back(device);
    rebuild();
    name_vertex->setValue(v);
    edge_from->setValue(v);
    print("Добавлено устройство " + vertex_text(v) + ".");
}

void GraphWindow::save_device(){
    if (vertex_count == 0){
        print_error("в сети нет устройств.");
        return;
    }
    int v = name_vertex->value();
    names[v] = name_text->text().trimmed();
    devices[v] = (Device)device_type->currentIndex();
    view->set_names(names);
    view->set_devices(devices);
    if (!steps.empty()){
        show_step(step_slider->value());
    }
}

void GraphWindow::show_device(int v){
    if (v < 0 || v >= vertex_count){
        name_text->clear();
        return;
    }
    name_text->setText(names[v]);
    device_type->setCurrentIndex((int)devices[v]);
}

QString GraphWindow::vertex_text(int v) const{
    if (names[v].isEmpty()){
        return QString::number(v);
    }
    return QString::number(v) + " (" + names[v] + ")";
}

void GraphWindow::rebuild(){
    close_steps();
    graph = make_graph(vertex_count, directed, edges);

    int last = std::max(0, vertex_count - 1);
    edge_from->setRange(0, last);
    edge_to->setRange(0, last);
    source->setRange(0, last);
    target->setRange(0, last);
    name_vertex->setRange(0, last);
    show_device(name_vertex->value());

    view->set_graph(vertex_count, directed, edges);
    view->set_names(names);
    view->set_devices(devices);
    time_label->setText("Время работы алгоритма: —");

    QString kind = directed ? "ориентированный" : "неориентированный";
    graph_info->setText("Граф: " + QString::number(vertex_count) + " вершин, " + QString::number(graph.EdgeCount()) + " рёбер, " + kind);
}

void GraphWindow::run_algorithm(){
    close_steps();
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

    time_label->setText("Время работы алгоритма: " + ms_text(ms));
    print("");
    print("--- Компоненты связности ---");
    print("Частей сети: " + QString::number(count) + ", время работы алгоритма: " + ms_text(ms));

    std::vector<std::vector<int>> groups(count);
    std::vector<int> colors;
    for (size_t v = 0; v < comp.GetSize(); ++v){
        groups[comp.Get(v)].push_back((int)v);
        colors.push_back(comp.Get(v));
    }
    int lines = 0;
    for (int c = 0; c < count && lines < MAX_PRINT_LINES; ++c){
        QString line = "Часть сети " + QString::number(c) + " (устройств: " + QString::number(groups[c].size()) + "):";
        for (size_t i = 0; i < groups[c].size() && i < 40; ++i){
            line += " " + vertex_text(groups[c][i]);
        }
        if (groups[c].size() > 40){
            line += " ...";
        }
        print(line);
        lines++;
    }
    if (count > MAX_PRINT_LINES){
        print("... ещё " + QString::number(count - MAX_PRINT_LINES) + " частей");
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
    time_label->setText("Время работы алгоритма: " + ms_text(ms));
    print("");
    print("--- " + name + " от вершины " + vertex_text(s) + " ---");
    print("Время работы алгоритма: " + ms_text(ms));

    int reachable = 0;
    for (int v = 0; v < vertex_count; ++v){
        if (dist.Get(v) != INF){
            reachable++;
        }
        if (v < MAX_PRINT_LINES){
            print("  до " + vertex_text(v) + ": " + dist_text(dist.Get(v)));
        }
    }
    if (vertex_count > MAX_PRINT_LINES){
        print("  ... ещё " + QString::number(vertex_count - MAX_PRINT_LINES) + " вершин");
    }
    print("Достижимо вершин: " + QString::number(reachable) + " из " + QString::number(vertex_count));

    if (dist.Get(t) == INF){
        print("До вершины " + vertex_text(t) + " пути нет.");
        return;
    }
    std::vector<int> path = restore_path(dist, s, t);
    QString line = "Самый быстрый маршрут:";
    for (size_t i = 0; i < path.size(); ++i){
        line += (i == 0 ? " " : " → ") + vertex_text(path[i]);
    }
    line += ", " + QString::number(dist.Get(t)) + " мс";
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

void GraphWindow::start_steps(){
    close_steps();
    if (vertex_count == 0){
        print_error("граф пуст.");
        return;
    }
    if (vertex_count > MAX_DRAW_VERTICES){
        print_error("по шагам можно смотреть графы до " + QString::number(MAX_DRAW_VERTICES) + " вершин.");
        return;
    }
    step_algorithm = algorithm->currentIndex();
    if (step_algorithm == 0 && directed){
        print_error("компоненты связности ищутся только в неориентированном графе.");
        return;
    }

    try{
        if (step_algorithm == 0){
            record_components();
        }
        else if (step_algorithm == 1){
            record_simple(source->value());
        }
        else{
            record_heap(source->value());
        }
    }
    catch (const std::exception& e){
        steps.clear();
        print_error(e.what());
        return;
    }

    {
        QSignalBlocker blocker(step_slider);
        step_slider->setRange(0, (int)steps.size() - 1);
        step_slider->setValue(0);
    }
    show_step(0);
    step_panel->show();
}

void GraphWindow::record_components(){
    Step step;
    step.values.assign(vertex_count, -1);
    steps.push_back(step);

    int current = 0;
    for (int start = 0; start < vertex_count; ++start){
        if (step.values[start] != -1){
            continue;
        }
        step.values[start] = current;
        step.extra = {start};
        step.head = 0;
        step.tail = 1;
        step.v = -1;
        step.u = start;
        step.relax = false;
        steps.push_back(step);

        while (step.head < step.tail){
            step.v = step.extra[step.head];
            step.u = -1;
            step.relax = false;
            step.head++;
            steps.push_back(step);

            for (int i = graph.NeighborBegin(step.v); i < graph.NeighborEnd(step.v); ++i){
                step.u = graph.Target(i);
                step.relax = true;
                if (step.values[step.u] == -1){
                    step.values[step.u] = current;
                    step.extra.push_back(step.u);
                    step.tail++;
                }
                steps.push_back(step);
            }
        }
        current++;
    }

    Step last;
    last.values = step.values;
    steps.push_back(last);
}

void GraphWindow::record_simple(int start){
    Step step;
    step.values.assign(vertex_count, INF);
    step.extra.assign(vertex_count, 0);
    step.values[start] = 0;
    steps.push_back(step);

    for (int k = 0; k < vertex_count; ++k){
        step.v = -1;
        step.relax = false;
        for (int i = 0; i < vertex_count; ++i){
            if (!step.extra[i] && step.values[i] != INF && (step.v == -1 || step.values[i] < step.values[step.v])){
                step.v = i;
            }
            step.u = i;
            steps.push_back(step);
        }
        if (step.v == -1){
            break;
        }
        step.extra[step.v] = 1;
        step.u = -1;
        steps.push_back(step);

        for (int i = graph.NeighborBegin(step.v); i < graph.NeighborEnd(step.v); ++i){
            step.u = graph.Target(i);
            step.relax = true;
            check_weight(graph.Weight(i));
            int d = step.values[step.v] + graph.Weight(i);
            if (d < step.values[step.u]){
                step.values[step.u] = d;
            }
            steps.push_back(step);
        }
    }

    step.v = -1;
    step.u = -1;
    step.relax = false;
    steps.push_back(step);
}

void GraphWindow::record_heap(int start){
    struct Item{
        int dist;
        int vertex;
        bool operator<(const Item& other) const{
            return dist > other.dist;
        }
    };

    Step step;
    step.values.assign(vertex_count, INF);
    step.values[start] = 0;
    std::priority_queue<Item> heap;
    heap.push(Item{0, start});

    auto save = [&]{
        step.extra.clear();
        step.extra_dist.clear();
        std::priority_queue<Item> rest = heap;
        while (!rest.empty()){
            step.extra.push_back(rest.top().vertex);
            step.extra_dist.push_back(rest.top().dist);
            rest.pop();
        }
        steps.push_back(step);
    };
    save();

    while (!heap.empty()){
        Item top = heap.top();
        heap.pop();
        step.v = top.vertex;
        step.d = top.dist;
        step.u = -1;
        step.relax = false;
        save();
        if (step.d > step.values[step.v]){
            continue;
        }

        for (int i = graph.NeighborBegin(step.v); i < graph.NeighborEnd(step.v); ++i){
            step.u = graph.Target(i);
            step.relax = true;
            check_weight(graph.Weight(i));
            int d = step.d + graph.Weight(i);
            if (d < step.values[step.u]){
                step.values[step.u] = d;
                heap.push(Item{d, step.u});
            }
            save();
        }
    }

    step.v = -1;
    step.u = -1;
    step.relax = false;
    save();
}

void GraphWindow::close_steps(){
    step_timer->stop();
    step_play->setText("Авто");
    steps.clear();
    step_panel->hide();
    view->clear_result();
}

void GraphWindow::toggle_play(){
    if (step_timer->isActive()){
        step_timer->stop();
        step_play->setText("Авто");
        return;
    }
    if (step_slider->value() == step_slider->maximum()){
        step_slider->setValue(0);
    }
    step_timer->start();
    step_play->setText("Пауза");
}

void GraphWindow::show_step(int index){
    if (index < 0 || index >= (int)steps.size()){
        return;
    }
    const Step& step = steps[index];

    if (step_algorithm == 0){
        view->set_components(step.values);
    }
    view->set_step(step_states(step), step.v, step.u, step.relax);
    fill_table(step);

    QString line = "Шаг " + QString::number(index + 1) + " из " + QString::number(steps.size());
    if (step.v != -1){
        line += "     v = " + vertex_text(step.v);
    }
    if (step.u != -1){
        line += "     " + QString(step_algorithm == 1 && !step.relax ? "i = " : "u = ") + vertex_text(step.u);
    }
    if (step_algorithm == 0){
        line += "     head = " + QString::number(step.head) + "     tail = " + QString::number(step.tail);
    }
    if (step_algorithm == 2 && step.v != -1){
        line += "     d = " + QString::number(step.d) + "     dist[v] = " + QString::number(step.values[step.v]);
    }
    step_label->setText(line);
}

std::vector<VertexState> GraphWindow::step_states(const Step& step) const{
    std::vector<VertexState> states(vertex_count, VertexState::None);
    if (step_algorithm == 0){
        return states;
    }
    for (int v = 0; v < vertex_count; ++v){
        if (step.values[v] == INF){
            continue;
        }
        bool done = true;
        if (step_algorithm == 1){
            done = step.extra[v] == 1;
        }
        else{
            for (size_t i = 0; i < step.extra.size(); ++i){
                if (step.extra[i] == v && step.extra_dist[i] == step.values[v]){
                    done = false;
                }
            }
        }
        states[v] = done ? VertexState::Done : VertexState::Waiting;
    }
    return states;
}

void GraphWindow::fill_table(const Step& step){
    int columns = std::max(vertex_count, (int)step.extra.size());
    step_table->clear();
    step_table->setColumnCount(columns);

    QStringList header;
    for (int i = 0; i < columns; ++i){
        header << QString::number(i);
    }
    step_table->setHorizontalHeaderLabels(header);

    bool has_names = false;
    for (const QString& name : names){
        if (!name.isEmpty()){
            has_names = true;
        }
    }
    int row = has_names ? 1 : 0;
    step_table->setRowCount(row + 2);
    if (has_names){
        set_row(0, "устройство", names);
    }

    std::vector<QString> values;
    for (int x : step.values){
        values.push_back(cell_text(x));
    }
    std::vector<QString> extra;
    for (size_t i = 0; i < step.extra.size(); ++i){
        if (step_algorithm == 2){
            extra.push_back("(" + QString::number(step.extra_dist[i]) + ", " + QString::number(step.extra[i]) + ")");
        }
        else{
            extra.push_back(QString::number(step.extra[i]));
        }
    }

    const QString value_titles[] = {"component", "dist", "dist"};
    const QString extra_titles[] = {"queue", "used", "heap"};
    set_row(row, value_titles[step_algorithm], values);
    set_row(row + 1, extra_titles[step_algorithm], extra);

    std::vector<VertexState> states = step_states(step);
    for (int v = 0; v < vertex_count; ++v){
        if (step_algorithm == 0 && step.values[v] != -1){
            mark_cell(row, v, component_color(step.values[v]));
        }
        if (states[v] == VertexState::Done){
            mark_cell(row, v, DONE_COLOR);
        }
        if (states[v] == VertexState::Waiting){
            mark_cell(row, v, WAITING_COLOR);
        }
    }
    if (step_algorithm == 0){
        for (int i = step.head; i < step.tail; ++i){
            mark_cell(row + 1, i, WAITING_COLOR);
        }
    }
    if (step_algorithm == 2 && !step.extra.empty()){
        mark_cell(row + 1, 0, WAITING_COLOR);
    }
    if (step.v != -1){
        mark_cell(row, step.v, CURRENT_COLOR);
    }
    if (step.u != -1){
        mark_cell(row, step.u, CHECKED_COLOR);
        step_table->scrollToItem(step_table->item(row, step.u));
    }

    int height = step_table->horizontalHeader()->sizeHint().height() + 24 * (row + 2) + 20;
    step_table->setFixedHeight(height);
}

void GraphWindow::set_row(int row, const QString& title, const std::vector<QString>& cells){
    step_table->setVerticalHeaderItem(row, new QTableWidgetItem(title));
    for (int i = 0; i < step_table->columnCount(); ++i){
        QString text = i < (int)cells.size() ? cells[i] : QString();
        auto* item = new QTableWidgetItem(text);
        item->setTextAlignment(Qt::AlignCenter);
        step_table->setItem(row, i, item);
    }
}

void GraphWindow::mark_cell(int row, int column, const QColor& color){
    QTableWidgetItem* item = step_table->item(row, column);
    item->setBackground(color);
    item->setForeground(DARK_TEXT);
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
        print("  " + vertex_text(edges[i].from) + arrow + vertex_text(edges[i].to) + "  задержка " + QString::number(edges[i].weight) + " мс");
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
