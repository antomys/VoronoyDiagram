#include "renderarea.h"

#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>

#include <algorithm>
#include <initializer_list>
#include <utility>

namespace {
constexpr double kMargin = 50.0;
}

RenderArea::RenderArea(QWidget *parent) : QWidget(parent)
{
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::white);
    setPalette(pal);
    setAutoFillBackground(true);
}

void RenderArea::setScene(QVector<QPointF> points, QVector<QLineF> voronoiEdges,
                          QVector<QLineF> delaunayEdges)
{
    m_points = std::move(points);
    m_voronoiEdges = std::move(voronoiEdges);
    m_delaunayEdges = std::move(delaunayEdges);
    update();
}

void RenderArea::setVoronoiVisible(bool visible)
{
    if (m_showVoronoi == visible)
        return;
    m_showVoronoi = visible;
    update();
}

void RenderArea::setDelaunayVisible(bool visible)
{
    if (m_showDelaunay == visible)
        return;
    m_showDelaunay = visible;
    update();
}

void RenderArea::paintEvent(QPaintEvent * /*event*/)
{
    // Fit all sites (and the reference point (10, 10)) plus a margin into the widget, keeping the
    // aspect ratio.
    double xmin = 10, xmax = 10, ymin = 10, ymax = 10;
    for (const QPointF &p : std::as_const(m_points)) {
        xmin = std::min(xmin, p.x());
        xmax = std::max(xmax, p.x());
        ymin = std::min(ymin, p.y());
        ymax = std::max(ymax, p.y());
    }
    xmin -= kMargin;
    ymin -= kMargin;
    xmax += kMargin;
    ymax += kMargin;
    const double scale = std::max((xmax - xmin) / std::max(1, width()),
                                  (ymax - ymin) / std::max(1, height()));
    const auto toScreen = [&](QPointF p) {
        return QPointF((p.x() - xmin) / scale, (p.y() - ymin) / scale);
    };

    QPainter painter(this);
    painter.setBrush(Qt::NoBrush);

    const auto drawEdges = [&](const QVector<QLineF> &edges, const QColor &color) {
        QPainterPath path;
        for (const QLineF &edge : edges) {
            path.moveTo(toScreen(edge.p1()));
            path.lineTo(toScreen(edge.p2()));
        }
        painter.setPen(QPen(color));
        painter.drawPath(path);
    };
    if (m_showVoronoi)
        drawEdges(m_voronoiEdges, Qt::red);
    if (m_showDelaunay)
        drawEdges(m_delaunayEdges, Qt::blue);

    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pointPen(Qt::black, 4, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(pointPen);
    for (int i = 0; i < m_points.size(); ++i) {
        const QPointF p = toScreen(m_points[i]);
        painter.drawPoint(p);
        painter.drawText(p + QPointF(5, 5), QString::number(i));
    }

    // Reference marks for the coordinate system.
    pointPen.setColor(Qt::blue);
    painter.setPen(pointPen);
    for (const QPointF &mark : {QPointF(0, 0), QPointF(50, 0), QPointF(0, 50)}) {
        const QPointF p = toScreen(mark);
        painter.drawPoint(p);
        painter.drawText(p + QPointF(5, 5),
                         QStringLiteral("(%1,%2)").arg(mark.x()).arg(mark.y()));
    }
}
