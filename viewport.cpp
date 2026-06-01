#include "viewport.h"

#include <QPainter>
#include <QPaintEvent>
#include <QColor>
#include <QPen>
#include <QPointF>
#include <QString>
#include <QFont>

Viewport::Viewport(QWidget *parent)
    : QWidget(parent), ctx_(nullptr) {
    setAutoFillBackground(true);
    setMinimumSize(420, 360);
}

void Viewport::setContext(AppContext *ctx) {
    ctx_ = ctx;
    refresh();
}

void Viewport::refresh() {
    if (ctx_ != nullptr)
        executeCommand(ctx_, CMD_PROJECT, "", 0, 0, 0, width(), height());
    update();
}

QSize Viewport::sizeHint() const {
    return QSize(720, 560);
}

void Viewport::resizeEvent(QResizeEvent *event) {
    Q_UNUSED(event);
    refresh();
}

void Viewport::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int w = width();
    const int h = height();
    painter.fillRect(rect(), QColor(24, 26, 32));

    if (ctx_ == nullptr || !ctx_->hasData) {
        painter.setPen(QColor(150, 155, 165));
        painter.drawText(rect(), Qt::AlignCenter,
                         QStringLiteral("Откройте CSV-файл для построения поверхности"));
        return;
    }

    const Segment2D *segs = ctx_->segments;
    const int count = ctx_->segmentCount;
    if (segs != nullptr && count > 0) {
        QPen pen(QColor(150, 220, 255));
        pen.setWidthF(1.0);
        painter.setPen(pen);
        for (int i = 0; i < count; ++i)
            painter.drawLine(QPointF(segs[i].a.x, segs[i].a.y),
                             QPointF(segs[i].b.x, segs[i].b.y));
    }

    const double cx = w / 2.0;
    const double cy = h / 2.0;
    const double L = 70.0;

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(24, 26, 32, 150));
    painter.drawEllipse(QPointF(cx, cy), L + 16.0, L + 16.0);

    QFont f = painter.font();
    f.setBold(true);
    painter.setFont(f);

    struct Axis { double dx, dy; QColor color; const char *pos; const char *neg; };
    const Axis axes[3] = {
        { 1.00,  0.30, QColor(230,  90,  80), "X", "-X" },
        { 0.00, -1.00, QColor( 90, 200, 100), "Y", "-Y" },
        {-0.80,  0.55, QColor( 90, 140, 255), "Z", "-Z" }
    };
    for (int a = 0; a < 3; ++a) {
        const QPointF o(cx, cy);
        const QPointF p(cx + axes[a].dx * L,       cy + axes[a].dy * L);
        const QPointF nn(cx - axes[a].dx * L * 0.7, cy - axes[a].dy * L * 0.7);

        QPen halo(QColor(0, 0, 0, 170));
        halo.setWidthF(4.0);
        painter.setPen(halo);
        painter.drawLine(o, p);
        painter.drawLine(o, nn);

        QPen posPen(axes[a].color);
        posPen.setWidthF(2.2);
        painter.setPen(posPen);
        painter.drawLine(o, p);

        QPen negPen(axes[a].color);
        negPen.setWidthF(1.2);
        painter.setPen(negPen);
        painter.drawLine(o, nn);

        painter.setPen(axes[a].color);
        painter.drawText(QPointF(p.x() + 4, p.y() + 4), QString::fromUtf8(axes[a].pos));
        painter.drawText(QPointF(nn.x() + 2, nn.y() + 2), QString::fromUtf8(axes[a].neg));
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(235, 235, 235));
    painter.drawEllipse(QPointF(cx, cy), 2.6, 2.6);
}
