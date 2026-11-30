#ifndef WINDOW_H
#define WINDOW_H

#include <QMainWindow>
#include <QPoint>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QTimer>

#include <cstdint>
#include <memory>
#include <vector>

#include "delaunay_build.h"
#include "point.h"

class QMessageBox;

namespace Ui {
class Window;
}

class Window : public QMainWindow
{
    Q_OBJECT

public:
    // Distance between the windows of consecutive instances.
    static constexpr int kCascadeStep = 32;

    // seed is only shown in the title; sites is the scene. instance is the one-based number of the
    // running instance (see InstanceSlot): it is shown in the title and sets the cascade offset.
    explicit Window(std::vector<Point> sites, std::uint32_t seed = 0, int instance = 1,
                    QWidget *parent = nullptr);
    ~Window() override;

    std::uint32_t seed() const { return m_seed; }
    int instance() const { return m_instance; }
    bool isAnimating() const { return m_animation.isActive(); }

    // Top-left corner of the frame of window number index (zero-based) among those cascaded inside
    // available. The positions step down and to the right by kCascadeStep, as many steps as fit
    // (at most 8, at least 3), and then start over; the run is centred in available. A window
    // that does not fit still gets its own positions with its top-left corner on screen, so its
    // title bar stays reachable.
    static QPoint cascadePosition(int index, const QRect &available, const QSize &frameSize);

private:
    void computeEvents();
    void undoLastEvent();
    void startAnimation();
    void stopAnimation();
    void animationStep();
    void showInfo();
    void placeOnScreen();

    void display(double t);
    void showState(int index, double t);

    std::unique_ptr<Ui::Window> ui;
    KineticDelaunay m_kinetic;
    QTimer m_animation;
    double m_animationTime = 0.0;
    std::uint32_t m_seed;
    int m_instance;
    QPointer<QMessageBox> m_infoBox;
};

#endif // WINDOW_H
