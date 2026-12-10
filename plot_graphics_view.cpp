#include "plot_graphics_view.h"
#include "qt_plot_view.h"

#include <QGraphicsItem>
#include <QMouseEvent>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {

#ifdef DARK_PLOT_THEME
constexpr auto background = Qt::black;
constexpr auto textColor = Qt::white;
constexpr auto majorColor = Qt::darkGray;
constexpr auto minorColor = Qt::gray;
constexpr auto xyColor = Qt::green;
constexpr auto uvColor = Qt::darkCyan;
constexpr auto wireColor = Qt::red;
#else
constexpr auto background = Qt::white;
constexpr auto textColor = Qt::black;
constexpr auto majorColor = Qt::gray;
constexpr auto minorColor = Qt::black;
constexpr auto xyColor = Qt::blue;
constexpr auto uvColor = Qt::cyan;
constexpr auto wireColor = Qt::blue;
#endif

QPointF point(const fpoint_t& p) { return QPointF(p.x, p.y); }

QGraphicsPathItem* circle(QGraphicsScene* scene, QColor color, bool hollow = false) {
    QPainterPath path;
    path.addEllipse(QPointF(), D_WIRE_PX * 0.5, D_WIRE_PX * 0.5);
    auto* item = scene->addPath(path, hollow ? QPen(color) : QPen(Qt::NoPen),
                                hollow ? QBrush(Qt::NoBrush) : QBrush(color));
    item->setFlag(QGraphicsItem::ItemIgnoresTransformations);
    item->hide();
    return item;
}

void place(QGraphicsPathItem* item, const fpoint_t* pt) {
    if (pt)
        item->setPos(point(*pt));
    item->setVisible(pt != nullptr);
}

} // namespace

PlotGraphicsView::PlotGraphicsView(QWidget* parent) : QGraphicsView(parent) {
    setScene(new QGraphicsScene(this));
    setMinimumSize(200, 200);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAlignment(Qt::AlignLeft | Qt::AlignTop);
    setTransformationAnchor(NoAnchor);
    setRenderHint(QPainter::Antialiasing);
    setCacheMode(CacheBackground);

    // Only the moving parts live above the cached drawing.
    m_link = scene()->addLine(QLineF(), QPen(Qt::blue, 2, Qt::DotLine));
    m_link->hide();
    m_xy = circle(scene(), xyColor);
    m_uv = circle(scene(), uvColor);
    m_bot = circle(scene(), Qt::red, true);
}

void PlotGraphicsView::setWire(const ContourList* list) {
    const fpoint_t* bot = list ? list->botPos() : nullptr;
    const fpoint_t* uv = list ? list->uvPos() : nullptr;
    const fpoint_t* xy = list ? list->xyPos() : nullptr;

    if (xy && uv)
        m_link->setLine(QLineF(point(*xy), point(*uv)));
    m_link->setVisible(xy && uv);

    m_xy->setBrush(uv ? xyColor : wireColor);
    place(m_xy, uv ? xy : (bot ? bot : xy));
    place(m_uv, uv);
    place(m_bot, uv ? bot : nullptr);
}

void PlotGraphicsView::addSquare(const QPointF& pt, const QColor& color, int size) {
    QPainterPath path;
    path.addRect(-size * 0.5, -size * 0.5, size, size);
    auto* item = scene()->addPath(path, QPen(color));
    item->setFlag(QGraphicsItem::ItemIgnoresTransformations);
    item->setPos(pt);
    m_squares.append(item);
}

void PlotGraphicsView::clearSquares() {
    qDeleteAll(m_squares);
    m_squares.clear();
}

void PlotGraphicsView::clearPlot() {
    clearSquares();
    setWire(nullptr);
    m_segments.clear();
    m_blocks.clear();
    m_bounds = ContourRange();
    m_trace = QPainterPath();
    resetCachedContent();
    viewport()->update();
}

// Geometry stays in machine coordinates, including when the axes are swapped.
bool PlotGraphicsView::Segment::operator==(const Segment& s) const {
    return a.x() == s.a.x() && a.y() == s.a.y() && b.x() == s.b.x() && b.y() == s.b.y()
        && radius == s.radius && color == s.color;
}

void PlotGraphicsView::beginContours() {
    clearSquares();
    m_count = 0;
    if (m_trace.elementCount() > 0) {
        m_trace = QPainterPath();
        resetCachedContent();
        viewport()->update();
    }
}

void PlotGraphicsView::addSegment(const SegmentEntity& entity, Qt::GlobalColor color) {
    Segment s;
    s.color = color;
    if (entity.type() == DXF_ENTITY_TYPE::ARC || entity.type() == DXF_ENTITY_TYPE::CIRCLE) {
        const auto& arc = static_cast<const SegmentArc&>(entity);
        s.a = point(arc.center());
        s.radius = arc.radius();
        s.b = s.radius > 0 ? QPointF(arc.startAngle(), arc.deltaAngle()) : s.a;
    }
    else {
        s.a = point(entity.point_0());
        s.b = point(entity.point_1());
    }

    const size_t block = m_count / blockSize;
    if (m_count == m_segments.size()) {
        m_segments.push_back(s);
        if (block == m_blocks.size())
            m_blocks.emplace_back();
        m_blocks[block].dirty = true;
    }
    else if (!(s == m_segments[m_count])) {
        m_segments[m_count] = s;
        m_blocks[block].dirty = true;
    }
    ++m_count;
}

void PlotGraphicsView::rebuildBlock(size_t index) {
    Block& block = m_blocks[index];
    block.curves.clear();
    const size_t end = std::min(m_count, (index + 1) * blockSize);

    for (size_t i = index * blockSize; i < end; ++i) {
        const Segment& s = m_segments[i];
        if (block.curves.empty() || block.curves.back().color != s.color)
            block.curves.push_back({QPainterPath(), {}, s.color});

        Curve& curve = block.curves.back();
        if (s.radius > 0) {
            // Qt measures positive angles towards negative Y in path coordinates.
            const double r = s.radius;
            const QRectF box(s.a.x() - r, s.a.y() - r, 2 * r, 2 * r);
            const double start = -qRadiansToDegrees(s.b.x());
            curve.path.arcMoveTo(box, start);
            curve.path.arcTo(box, start, -qRadiansToDegrees(s.b.y()));
        }
        else if (s.a.x() == s.b.x() && s.a.y() == s.b.y())
            curve.points.append(s.a);
        else {
            curve.path.moveTo(s.a);
            curve.path.lineTo(s.b);
        }
    }
    block.dirty = false;
}

ContourRange PlotGraphicsView::endContours() {
    bool changed = m_count != m_segments.size();
    if (changed) {
        m_segments.resize(m_count);
        m_blocks.resize((m_count + blockSize - 1) / blockSize);
        if (m_count % blockSize)
            m_blocks.back().dirty = true;
    }

    for (size_t i = 0; i < m_blocks.size(); ++i) {
        if (m_blocks[i].dirty) {
            rebuildBlock(i);
            changed = true;
        }
    }

    if (changed) {
        m_bounds = ContourRange();
        for (const Block& block : m_blocks) {
            for (const Curve& curve : block.curves) {
                if (!curve.path.isEmpty()) {
                    const QRectF r = curve.path.boundingRect();
                    m_bounds.append(QVector<QPointF>{r.topLeft(), r.bottomRight()});
                }
                if (!curve.points.isEmpty())
                    m_bounds.append(curve.points);
            }
        }
        resetCachedContent();
        viewport()->update();
    }
    return m_bounds;
}

void PlotGraphicsView::setTrace(const QVector<QPointF>& pts, const QPen& pen, const QColor& tipColor) {
    clearSquares();
    m_segments.clear();
    m_blocks.clear();
    m_bounds = ContourRange();
    m_link->hide();
    m_uv->hide();
    m_bot->hide();
    m_xy->setBrush(tipColor);
    m_xy->setPos(pts.last());
    m_xy->show();

    // CenterWidget normally appends one point. Reuse the path if its prefix still matches.
    int count = m_trace.elementCount();
    if (count > pts.size())
        count = 0;
    for (int i = 0; i < count; ++i) {
        const auto p = m_trace.elementAt(i);
        if (p.x != pts[i].x() || p.y != pts[i].y()) {
            count = 0;
            break;
        }
    }
    if (!count) {
        m_trace = QPainterPath();
        m_trace.moveTo(pts.first());
        count = 1;
    }
    for (qsizetype i = count; i < pts.size(); ++i)
        m_trace.lineTo(pts[i]);

    m_tracePen = pen;
    resetCachedContent();
    viewport()->update();
}

void PlotGraphicsView::drawCurves(QPainter& painter) const {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(Qt::NoBrush);

    // Cosmetic pen widths are physical pixels. CNC3 specifies logical pixels.
    const qreal dpr = painter.device()->devicePixelRatioF();
    if (!m_trace.isEmpty()) {
        QPen pen = m_tracePen;
        pen.setCosmetic(true);
        pen.setWidthF(pen.widthF() * dpr);
        painter.setPen(pen);
        painter.drawPath(m_trace);
    }

    // Highlighted segments must stay visible even where contours overlap.
    for (bool highlight : {false, true}) {
        for (const Block& block : m_blocks) {
            for (const Curve& curve : block.curves) {
                const bool selected = curve.color == Qt::yellow || curve.color == Qt::cyan;
                if (selected != highlight)
                    continue;

                QPen pen(curve.color, 2 * dpr);
                pen.setCosmetic(true);
                painter.setPen(pen);
                painter.drawPath(curve.path);
                if (!curve.points.isEmpty()) {
                    pen.setWidthF(5 * dpr);
                    pen.setCapStyle(Qt::RoundCap);
                    painter.setPen(pen);
                    painter.drawPoints(curve.points.constData(), int(curve.points.size()));
                }
            }
        }
    }
}

void PlotGraphicsView::setAxes(const ContourRange& range, bool swapXY, bool inverseX,
                               bool inverseY, bool showXY) {
    if (m_range.valid && m_range.x_min == range.x_min && m_range.x_max == range.x_max &&
        m_range.y_min == range.y_min && m_range.y_max == range.y_max &&
        m_swapXY == swapXY && m_inverseX == inverseX && m_inverseY == inverseY && m_showXY == showXY)
        return;

    m_range = range;
    m_swapXY = swapXY;
    m_inverseX = inverseX;
    m_inverseY = inverseY;
    m_showXY = showXY;
    fitPlot();
}

static QString tickLabel(double value, double step) {
    if (std::abs(value) < step / 2)
        return QStringLiteral("0");

    const int digits = std::max(0, int(-std::floor(std::log10(step))));
    if (digits > 6 || std::abs(value) >= 1e8) {
        const int decimals = std::clamp(int(std::floor(std::log10(std::abs(value) / step))), 0, 14);
        return QString::number(value, 'e', decimals);
    }
    return QString::number(value, 'f', digits);
}

void PlotGraphicsView::fitPlot() {
    const QSize size = viewport()->size();
    if (!m_range.valid || size.isEmpty())
        return;

    const QFontMetrics fm(font());
    const int labelHeight = fm.height();
    const int title = m_showXY ? labelHeight + 4 : 0;
    const double pad = D_WIRE_PX * 0.5 + 4;

    // Estimate label space, then repeat with the measured tick lengths.
    int left = fm.horizontalAdvance(QStringLiteral("-000.00")) + 10;
    double scale = 1;
    for (int pass = 0; pass < 3; ++pass) {
        left = std::min(left, size.width() / 2);
        m_canvas = QRectF(left, title + labelHeight / 2,
                          std::max(1, size.width() - left - title - 5),
                          std::max(1, size.height() - title - 2 * labelHeight - 10));

        const double mmPerPixel = std::max(m_range.width() / std::max(1.0, m_canvas.width() - 2 * pad),
                                           m_range.height() / std::max(1.0, m_canvas.height() - 2 * pad));
        scale = mmPerPixel > 0 ? 1.0 / mmPerPixel : 1.0;
        const double dx = m_canvas.width() / (2 * scale);
        const double dy = m_canvas.height() / (2 * scale);
        const double step = QtPlotView::calcPlotStep(0, 55 / scale, 1);
        auto labelWidth = [&](double center, double half) {
            return std::max(fm.horizontalAdvance(tickLabel(center - half, step)),
                            fm.horizontalAdvance(tickLabel(center + half, step)));
        };
        const int spacing = std::max({55, labelHeight + 8, labelWidth(m_range.meanX(), dx) + 12});
        m_step = QtPlotView::calcPlotStep(0, spacing / scale, 1);
        const int measured = labelWidth(m_range.meanY(), dy) + 10;
        if (left == measured)
            break;
        left = measured;
    }

    const double sx = m_inverseX ? -scale : scale;
    const double sy = m_inverseY ? scale : -scale;
    const QPointF center = m_canvas.center();
    const double tx = center.x() - sx * m_range.meanX();
    const double ty = center.y() - sy * m_range.meanY();
    const QTransform matrix = m_swapXY ? QTransform(0, sy, sx, 0, tx, ty)
                                       : QTransform(sx, 0, 0, sy, tx, ty);

    // Leave one pixel of slack to avoid integer scrollbar rounding.
    setSceneRect(matrix.inverted().mapRect(QRectF(0, 0, size.width() - 1, size.height() - 1)));
    setTransform(matrix);
    m_link->setPen(QPen(Qt::blue, 2 / scale, Qt::DotLine));
    resetCachedContent();
    viewport()->update();
}

void PlotGraphicsView::drawGrid(QPainter& painter) const {
    painter.save();
    painter.resetTransform();
    painter.fillRect(viewport()->rect(), background);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setFont(font());

    const QTransform map = viewportTransform();
    const QFontMetrics fm(font());
    const int h = fm.height();
    const double unit = std::pow(10.0, std::floor(std::log10(m_step)));
    const int subdivisions = qRound(m_step / unit) == 2 ? 2 : 5;
    const double minor = m_step / subdivisions;

    // Axis labels refer to the displayed axes. The grid follows the actual scene transform.
    for (bool horizontal : {true, false}) {
        const double origin = horizontal ? map.dx() : map.dy();
        const double slope = horizontal ? (m_swapXY ? map.m21() : map.m11())
                                        : (m_swapXY ? map.m12() : map.m22());
        const double first = horizontal ? m_canvas.left() : m_canvas.top();
        const double last = horizontal ? m_canvas.right() : m_canvas.bottom();
        const double a = (first - origin) / slope;
        const double b = (last - origin) / slope;
        const double start = std::ceil(std::min(a, b) / m_step);
        const int count = int(std::ceil(std::abs(b - a) / minor)) + subdivisions;

        for (int i = -subdivisions + 1; i <= count; ++i) {
            const double value = start * m_step + i * minor;
            const double pos = origin + slope * value;
            if (pos < first || pos > last)
                continue;

            const bool major = i % subdivisions == 0;
            painter.setPen(major ? QPen(majorColor, 1) : QPen(minorColor, 1, Qt::DotLine));
            if (horizontal)
                painter.drawLine(QLineF(pos, m_canvas.top(), pos, m_canvas.bottom()));
            else
                painter.drawLine(QLineF(m_canvas.left(), pos, m_canvas.right(), pos));

            if (!major)
                continue;

            painter.setPen(textColor);
            const QString label = tickLabel(value, m_step);
            if (horizontal) {
                const int w = fm.horizontalAdvance(label) + 4;
                if (pos + w / 2.0 <= viewport()->width() && pos - w / 2.0 >= 0)
                    painter.drawText(QRectF(pos - w / 2.0, m_canvas.bottom() + 4, w, h),
                                     Qt::AlignCenter, label);
            }
            else {
                painter.drawText(QRectF(0, pos - h / 2.0, m_canvas.left() - 5, h),
                                 Qt::AlignRight | Qt::AlignVCenter, label);
            }
        }
    }

    painter.setPen(textColor);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(m_canvas);
    if (m_showXY) {
        painter.drawText(QRectF(m_canvas.right() + 2, m_canvas.bottom() - h / 2.0, h, h),
                         Qt::AlignCenter, m_swapXY ? QStringLiteral("Y") : QStringLiteral("X"));
        painter.drawText(QRectF(m_canvas.left() - h / 2.0, 1, h, h),
                         Qt::AlignCenter, m_swapXY ? QStringLiteral("X") : QStringLiteral("Y"));
    }
    painter.restore();
}

void PlotGraphicsView::drawBackground(QPainter* painter, const QRectF&) {
    painter->save();
    drawGrid(*painter);
    drawCurves(*painter);
    painter->restore();
}

void PlotGraphicsView::resizeEvent(QResizeEvent* event) {
    QGraphicsView::resizeEvent(event);
    fitPlot();
}

void PlotGraphicsView::changeEvent(QEvent* event) {
    QGraphicsView::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        fitPlot();
}

void PlotGraphicsView::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || !m_canvas.contains(event->position()) ||
        (event->modifiers() != Qt::NoModifier && event->modifiers() != Qt::ControlModifier)) {
        event->ignore();
        return;
    }

    const QPointF pt = viewportTransform().inverted().map(event->position());
    event->accept();
    if (event->modifiers() == Qt::ControlModifier)
        emit controlSelected(pt);
    else
        emit selected(pt);
}
