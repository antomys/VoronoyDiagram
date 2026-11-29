#ifndef RENDERAREA_H
#define RENDERAREA_H

#include <QLineF>
#include <QPointF>
#include <QVector>
#include <QWidget>

// Draws the sites, the Voronoi diagram (red) and the Delaunay triangulation (blue), scaled to fit.
class RenderArea : public QWidget
{
    Q_OBJECT

public:
    explicit RenderArea(QWidget *parent = nullptr);

    void setScene(QVector<QPointF> points, QVector<QLineF> voronoiEdges,
                  QVector<QLineF> delaunayEdges);

public slots:
    void setVoronoiVisible(bool visible);
    void setDelaunayVisible(bool visible);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<QPointF> m_points;
    QVector<QLineF> m_voronoiEdges;
    QVector<QLineF> m_delaunayEdges;
    bool m_showVoronoi = true;
    bool m_showDelaunay = true;
};

#endif // RENDERAREA_H
