#ifndef LED_INDICATOR_H
#define LED_INDICATOR_H

#include <QColor>
#include <QWidget>

class LedIndicator : public QWidget
{
public:
    enum class Shape { Round, Square };

    explicit LedIndicator(const QColor& color = Qt::red, QWidget* parent = nullptr, Shape shape = Shape::Round);

    void setChecked(bool checked);
    bool isChecked() const { return m_checked; }

    void setShape(Shape shape);
    Shape shape() const { return m_shape; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    QColor m_color;
    Shape m_shape;
    bool m_checked = false;
};

#endif // LED_INDICATOR_H
