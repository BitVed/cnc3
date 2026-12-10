#ifndef QT_PLOT_VIEW_H
#define QT_PLOT_VIEW_H

#include <QPointer>
#include <QWidget>
#include "contour_list.h"

#define D_WIRE_PX (15)
#define INPUT_SQUARE_PX (10)

class PlotGraphicsView;

class QtPlotView : public QObject {
    Q_OBJECT

    bool m_owner {true};
    QPointer<PlotGraphicsView> m_view;
    ContourRange m_range {0, 100, 0, 100};
    bool m_swapXY {false}, m_inverseX {false}, m_inverseY {false};
    bool m_showXY {false};

    void connectView();
    void updateAxes();
    void plotContours(const ContourList* list, const Contour* single);

public:
    explicit QtPlotView(QObject *parent = nullptr);
    QtPlotView(const QtPlotView& other);
    QtPlotView(QtPlotView&& other);
    ~QtPlotView() override;

    QWidget* get() const;
    QWidget* widget();
    QSize size() const;
    const ContourRange& range() const { return m_range; }

    void plot(const ContourList& contourList, const QSize& frameSize);
    void plot(const ContourList& contourList);

    void plot(const Contour& contour, const QSize& frameSize);
    void plot(const Contour& contour);

    void plot(QVector<QPointF>& pts, ContourRange& range, const QSize& frameSize,
              const QColor& color, const QColor& tipColor, int width, Qt::PenStyle style);
    void plot(QVector<QPointF>& pts, ContourRange& range,
              const QColor& color, const QColor& tipColor, int width, Qt::PenStyle style);
    void plot(QVector<QPointF>& pts, const QColor& color, const QColor& tipColor,
              int width, Qt::PenStyle style);

    void emptyPlot(const QSize& frameSize);
    void emptyPlot();

    bool onResizeEvent(const QSize& size);

    static void copy_back(std::vector<fpoint_t>& pts, const std::vector<fpoint_t>& ent_pts);
    static void copy_back(QVector<QPointF>& pts, const std::vector<fpoint_t>& ent_pts);

    void addSymbolSquare(const fpoint_t* const botPoint, const QColor& botColor,
                         int size = INPUT_SQUARE_PX);

    bool isSwapXY() const;
    void setSwapXY(bool value);
    bool isInverseX() const;
    void setInverseX(bool value);
    bool isInverseY() const;
    void setInverseY(bool value);
    bool isShowXY() const;
    void setShowXY(bool value);

    static double calcPlotStep(double min, double max, size_t n);

private slots:
    void on_selected(const QPointF& pos);
    void on_controlSelected(const QPointF& pos);

signals:
    void clicked(const QPointF& pt);
    void controlClicked(const QPointF& pt);
};

#endif // QT_PLOT_VIEW_H
