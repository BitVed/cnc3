#ifndef PLOT_GRAPHICS_VIEW_H
#define PLOT_GRAPHICS_VIEW_H

#include <QGraphicsView>
#include <QPainterPath>
#include <vector>
#include "contour_range.h"

class QGraphicsPathItem;
class QGraphicsLineItem;
class ContourList;
class SegmentEntity;

class PlotGraphicsView : public QGraphicsView {
    Q_OBJECT

    // The model can be edited in place. Compare values, never addresses.
    struct Segment {
        QPointF a, b; // line endpoints, or arc center and (start angle, sweep)
        double radius = 0;
        Qt::GlobalColor color = Qt::transparent;
        bool operator==(const Segment& other) const;
    };

    struct Curve {
        QPainterPath path;
        QVector<QPointF> points;
        Qt::GlobalColor color;
    };

    // Limit the work when the current segment or selection changes.
    struct Block {
        std::vector<Curve> curves;
        bool dirty = true;
    };
    static constexpr size_t blockSize = 256;
    std::vector<Segment> m_segments;
    std::vector<Block> m_blocks;
    size_t m_count = 0;
    ContourRange m_bounds;

    QPainterPath m_trace;
    QPen m_tracePen;

    QGraphicsLineItem *m_link;
    QGraphicsPathItem *m_xy, *m_uv, *m_bot;
    QVector<QGraphicsPathItem*> m_squares;

    ContourRange m_range;
    bool m_swapXY = false, m_inverseX = false, m_inverseY = false, m_showXY = false;
    QRectF m_canvas;
    double m_step = 1;

    void rebuildBlock(size_t index);
    void fitPlot();
    void drawGrid(QPainter& painter) const;
    void drawCurves(QPainter& painter) const;
    void clearSquares();

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

public:
    explicit PlotGraphicsView(QWidget* parent = nullptr);

    void setAxes(const ContourRange& range, bool swapXY, bool inverseX, bool inverseY, bool showXY);
    void beginContours();
    void addSegment(const SegmentEntity& entity, Qt::GlobalColor color);
    ContourRange endContours();
    void setWire(const ContourList* list);
    void setTrace(const QVector<QPointF>& points, const QPen& pen, const QColor& tipColor);
    void addSquare(const QPointF& point, const QColor& color, int size);
    void clearPlot();

signals:
    void selected(const QPointF& pt);
    void controlSelected(const QPointF& pt);
};

#endif // PLOT_GRAPHICS_VIEW_H
