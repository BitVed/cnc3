#include "qt_plot_view.h"
#include "plot_graphics_view.h"
#include <cmath>

namespace {

ContourRange transpose(const ContourRange& r) {
    return r.valid ? ContourRange(r.y_min, r.y_max, r.x_min, r.x_max) : ContourRange();
}

Qt::GlobalColor segmentColor(bool top, bool passed, bool selected) {
    if (selected)
        return top ? Qt::cyan : Qt::yellow;
    if (passed)
        return top ? Qt::darkRed : Qt::red;
#ifdef DARK_PLOT_THEME
    return top ? Qt::darkCyan : Qt::green;
#else
    return top ? Qt::darkBlue : Qt::blue;
#endif
}

} // namespace

QtPlotView::QtPlotView(QObject* parent) :
    QObject(parent), m_view(new PlotGraphicsView)
{
    connectView();
    updateAxes();
}

// As in the original class, a copy has its own empty child widget.
QtPlotView::QtPlotView(const QtPlotView& other) :
    QObject(other.parent()), m_view(new PlotGraphicsView(other.get())),
    m_range(other.m_range), m_swapXY(other.m_swapXY), m_inverseX(other.m_inverseX),
    m_inverseY(other.m_inverseY), m_showXY(other.m_showXY)
{
    connectView();
    updateAxes();
}

QtPlotView::QtPlotView(QtPlotView&& other) :
    QObject(other.parent()), m_owner(other.m_owner), m_view(other.m_view),
    m_range(other.m_range), m_swapXY(other.m_swapXY), m_inverseX(other.m_inverseX),
    m_inverseY(other.m_inverseY), m_showXY(other.m_showXY)
{
    if (m_view) {
        disconnect(m_view, nullptr, &other, nullptr);
        connectView();
    }
    other.m_view.clear();
    other.m_owner = false;
}

QtPlotView::~QtPlotView() {
    if (m_owner)
        delete m_view.data();
}

void QtPlotView::connectView() {
    connect(m_view, &PlotGraphicsView::selected, this, &QtPlotView::on_selected);
    connect(m_view, &PlotGraphicsView::controlSelected, this, &QtPlotView::on_controlSelected);
}

QWidget* QtPlotView::get() const { return m_view.data(); }

QWidget* QtPlotView::widget() {
    m_owner = false;
    return get();
}

QSize QtPlotView::size() const { return m_view ? m_view->size() : QSize(0, 0); }

void QtPlotView::emptyPlot(const QSize&) { emptyPlot(); }

void QtPlotView::emptyPlot() {
    if (!m_view)
        return;

    m_view->clearPlot();
    m_range = ContourRange(0, 100, 0, 100);
    updateAxes();
}

void QtPlotView::plot(const ContourList& list, const QSize&) { plot(list); }
void QtPlotView::plot(const ContourList& list) { plotContours(&list, nullptr); }
void QtPlotView::plot(const Contour& contour, const QSize&) { plot(contour); }
void QtPlotView::plot(const Contour& contour) { plotContours(nullptr, &contour); }

void QtPlotView::plotContours(const ContourList* list, const Contour* single) {
    if (!m_view)
        return;

    m_view->beginContours();
    if (single) {
        for (const SegmentEntity* ent : single->entities())
            if (ent)
                m_view->addSegment(*ent, segmentColor(false, false, false));
    }
    else {
        int ctr = 0;
        for (const ContourPair& pair : list->contours()) {
            const bool whole = list->isContourSelected() && list->selectedContour() == size_t(ctr);
            for (int col = 0; col < 2; ++col) {
                const Contour* contour = col ? pair.top() : pair.bot();
                if (!contour)
                    continue;

                int row = 0;
                for (const SegmentEntity* ent : contour->entities()) {
                    if (ent) {
                        const bool passed = ctr < list->currentContourNumber() ||
                            (ctr == list->currentContourNumber() && row <= list->currentSegmentNumber());
                        const bool selected = whole || list->isSelected(ctr, row, col);
                        m_view->addSegment(*ent, segmentColor(col != 0, passed, selected));
                    }
                    ++row;
                }
            }
            ++ctr;
        }
    }

    ContourRange bounds = m_view->endContours();
    if (!bounds.valid && list) {
        for (const fpoint_t* pt : {list->botPos(), list->xyPos(), list->uvPos()})
            if (pt)
                bounds.append(QVector<QPointF>{{pt->x, pt->y}});
    }

    if (!bounds.valid)
        bounds = ContourRange(0, 100, 0, 100);

    m_range = m_swapXY ? transpose(bounds) : bounds;
    updateAxes();
    m_view->setWire(list);
}

void QtPlotView::plot(QVector<QPointF>& pts, ContourRange& range, const QSize&,
                      const QColor& color, const QColor& tipColor, int width, Qt::PenStyle style) {
    plot(pts, range, color, tipColor, width, style);
}

void QtPlotView::plot(QVector<QPointF>& pts, ContourRange& range,
                      const QColor& color, const QColor& tipColor, int width, Qt::PenStyle style) {
    if (!m_view)
        return;
    if (pts.isEmpty()) {
        emptyPlot();
        return;
    }

    // Keep the caller's search limits in display coordinates. Never transpose its samples.
    ContourRange bounds = m_swapXY ? transpose(range) : range;
    bounds.append(pts);
    range = m_swapXY ? transpose(bounds) : bounds;
    m_range = range;

    m_view->setTrace(pts, QPen(color, width, style), tipColor);
    updateAxes();
}

void QtPlotView::plot(QVector<QPointF>& pts, const QColor& color, const QColor& tipColor,
                      int width, Qt::PenStyle style) {
    ContourRange range;
    plot(pts, range, color, tipColor, width, style);
}

void QtPlotView::addSymbolSquare(const fpoint_t* const pt, const QColor& color, int size) {
    if (m_view && pt && size > 0)
        m_view->addSquare(QPointF(pt->x, pt->y), color, size);
}

void QtPlotView::updateAxes() {
    if (m_view)
        m_view->setAxes(m_range, m_swapXY, m_inverseX, m_inverseY, m_showXY);
}

bool QtPlotView::onResizeEvent(const QSize&) {
    // Parent size estimates can arrive before the layout resizes the real viewport.
    if (!m_view || !m_range.valid)
        return false;
    updateAxes();
    return true;
}

bool QtPlotView::isSwapXY() const { return m_swapXY; }
bool QtPlotView::isInverseX() const { return m_inverseX; }
bool QtPlotView::isInverseY() const { return m_inverseY; }
bool QtPlotView::isShowXY() const { return m_showXY; }

void QtPlotView::setSwapXY(bool value) {
    if (m_swapXY != value) {
        m_swapXY = value;
        m_range = transpose(m_range);
        updateAxes();
    }
}

void QtPlotView::setInverseX(bool value) {
    if (m_inverseX != value) {
        m_inverseX = value;
        updateAxes();
    }
}

void QtPlotView::setInverseY(bool value) {
    if (m_inverseY != value) {
        m_inverseY = value;
        updateAxes();
    }
}

void QtPlotView::setShowXY(bool value) {
    if (m_showXY != value) {
        m_showXY = value;
        updateAxes();
    }
}

void QtPlotView::copy_back(std::vector<fpoint_t>& pts, const std::vector<fpoint_t>& ent_pts) {
    for (const fpoint_t& pt : ent_pts)
        if (pts.empty() || pts.back() != pt)
            pts.push_back(pt);
}

void QtPlotView::copy_back(QVector<QPointF>& pts, const std::vector<fpoint_t>& ent_pts) {
    for (const fpoint_t& pt : ent_pts)
        if (pts.isEmpty() || fpoint_t(pts.last().x(), pts.last().y()) != pt)
            pts.append(QPointF(pt.x, pt.y));
}

double QtPlotView::calcPlotStep(double min, double max, size_t n) {
    if (!n)
        return 0;

    const double raw = std::abs(max - min) / n;
    if (!(raw > 0) || !std::isfinite(raw))
        return 0;

    const double unit = std::pow(10.0, std::floor(std::log10(raw)));
    for (double factor : {1.0, 2.0, 5.0})
        if (raw <= factor * unit)
            return factor * unit;
    return 10 * unit;
}

void QtPlotView::on_selected(const QPointF& pt) { emit clicked(pt); }
void QtPlotView::on_controlSelected(const QPointF& pt) { emit controlClicked(pt); }
