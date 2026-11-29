#include "led_indicator.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPalette>
#include <QRadialGradient>
#include <QSizePolicy>

LedIndicator::LedIndicator(const QColor& color, QWidget* parent, Shape shape)
    : QWidget(parent), m_color(color), m_shape(shape)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void LedIndicator::setChecked(bool checked)
{
    if (m_checked == checked)
        return;

    m_checked = checked;
    update();
}

void LedIndicator::setShape(Shape shape)
{
    if (m_shape == shape)
        return;

    m_shape = shape;
    update();
}

QSize LedIndicator::sizeHint() const
{
    const int d = qMax(24, qRound(fontMetrics().height() * 1.2));
    return QSize(d, d);
}

QSize LedIndicator::minimumSizeHint() const
{
    return sizeHint();
}

void LedIndicator::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);

    if (event->type() == QEvent::FontChange) {
        updateGeometry();
        update();
    } else if (event->type() == QEvent::PaletteChange) {
        update();
    }
}

void LedIndicator::paintEvent(QPaintEvent*)
{
    const qreal d = qMin(width(), height());
    if (d < 8)
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF r((width() - d) / 2.0, (height() - d) / 2.0, d, d);
    r.adjust(1, 1, -1, -1);

    const bool dark = palette().color(QPalette::Window).lightness() < 128;

    // Lamp bezel: readable against both light and dark palettes.
    p.setPen(dark ? QColor(0x87, 0x94, 0x9F) : QColor(0x62, 0x69, 0x70));
    p.setBrush(dark ? QColor(0x20, 0x2A, 0x32) : QColor(0xA0, 0xA7, 0xAD));

    if (m_shape == Shape::Round)
        p.drawEllipse(r);
    else
        p.drawRoundedRect(r, 2, 2);

    // The lamp remains neutral when inactive; it is not a ready indicator.
    r.adjust(2, 2, -2, -2);
    const QColor color = m_checked ? m_color : QColor(0x4D, 0x53, 0x58);

    QRadialGradient lens(r.center(), r.width() * 0.65, QPointF(r.left() + r.width() * 0.30, r.top() + r.height() * 0.25));
    lens.setColorAt(0.0, color.lighter(m_checked ? 145 : 115));
    lens.setColorAt(0.55, color);
    lens.setColorAt(1.0, color.darker(135));

    p.setPen(Qt::NoPen);
    p.setBrush(QBrush(lens));

    if (m_shape == Shape::Round)
        p.drawEllipse(r);
    else
        p.drawRoundedRect(r, 1, 1);
}
