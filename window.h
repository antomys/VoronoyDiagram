#ifndef WINDOW_H
#define WINDOW_H

#include <QMainWindow>
#include <QTimer>

#include <memory>
#include <vector>

#include "delaunay_build.h"
#include "point.h"

namespace Ui {
class Window;
}

class Window : public QMainWindow
{
    Q_OBJECT

public:
    explicit Window(std::vector<Point> sites, QWidget *parent = nullptr);
    ~Window() override;

private:
    void computeEvents();
    void undoLastEvent();
    void startAnimation();
    void stopAnimation();
    void animationStep();
    void showInfo();

    void display(double t);
    void showState(int index, double t);

    std::unique_ptr<Ui::Window> ui;
    KineticDelaunay m_kinetic;
    QTimer m_animation;
    double m_animationTime = 0.0;
};

#endif // WINDOW_H
