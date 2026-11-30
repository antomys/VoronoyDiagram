#include "window.h"
#include "ui_window.h"

#include <QApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QMessageBox>

#include <utility>

namespace {
constexpr int kFrameIntervalMs = 10;
// Each frame advances the time by speed / kFramesPerSpeedUnit.
constexpr double kFramesPerSpeedUnit = 10.0;
} // namespace

Window::Window(std::vector<Point> sites, QWidget *parent)
    : QMainWindow(parent), ui(std::make_unique<Ui::Window>())
{
    ui->setupUi(this);
    setWindowTitle(tr("Moving Voronoi Diagram %1").arg(QApplication::applicationVersion()));

    m_animation.setInterval(kFrameIntervalMs);
    connect(&m_animation, &QTimer::timeout, this, &Window::animationStep);

    connect(ui->updateButton, &QPushButton::clicked, this, &Window::computeEvents);
    connect(ui->backButton, &QPushButton::clicked, this, &Window::undoLastEvent);
    connect(ui->startButton, &QPushButton::clicked, this, &Window::startAnimation);
    connect(ui->stopButton, &QPushButton::clicked, this, &Window::stopAnimation);
    connect(ui->showTimeButton, &QPushButton::clicked, this,
            [this] { display(ui->timeIn->value()); });
    connect(ui->infoButton, &QPushButton::clicked, this, &Window::showInfo);
    connect(ui->showDelaunay, &QCheckBox::toggled, ui->renderArea, &RenderArea::setDelaunayVisible);
    connect(ui->showVoronoi, &QCheckBox::toggled, ui->renderArea, &RenderArea::setVoronoiVisible);

    m_kinetic.reset(std::move(sites));
    showState(0, 0.0);
}

Window::~Window() = default;

void Window::display(double t)
{
    // Compute the events up to t first: without them the state would be an older triangulation
    // drawn with the current positions, whose edges cross.
    const bool failedBefore = m_kinetic.hasError();
    showState(m_kinetic.computeStateAt(t), t);
    if (m_kinetic.hasError() && !failedBefore)
        ui->statusBar->showMessage(tr("Stopped computing events: the triangulation became "
                                      "inconsistent at t = %1")
                                       .arg(m_kinetic.stateTime(m_kinetic.stateCount() - 1)));
}

void Window::showState(int index, double t)
{
    const Triangulation &state = m_kinetic.state(index);
    ui->timeIn->setValue(t);
    ui->renderArea->setScene(m_kinetic.sitePositions(t), m_kinetic.voronoiEdges(state, t),
                             m_kinetic.delaunayEdges(state, t));
}

void Window::computeEvents()
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QElapsedTimer timer;
    timer.start();
    int computed = 0;
    while (m_kinetic.advance())
        ++computed;
    const double seconds = static_cast<double>(timer.elapsed()) / 1000.0;
    QApplication::restoreOverrideCursor();

    const int last = m_kinetic.stateCount() - 1;
    QString message = tr("Computed %1 new events in %2 s; %3 events in total, the last at t = %4")
                          .arg(computed)
                          .arg(seconds, 0, 'f', 3)
                          .arg(last)
                          .arg(m_kinetic.stateTime(last));
    if (m_kinetic.hasError())
        message += tr(" (stopped: the triangulation became inconsistent)");
    qDebug().noquote() << message;
    ui->statusBar->showMessage(message);

    display(ui->timeIn->value());
}

void Window::undoLastEvent()
{
    if (!m_kinetic.undo())
        return;
    const int last = m_kinetic.stateCount() - 1;
    showState(last, m_kinetic.stateTime(last));
}

void Window::startAnimation()
{
    if (ui->speed->value() == 0)
        return;
    m_animationTime = ui->timeIn->value();
    m_animation.start();
}

void Window::stopAnimation()
{
    m_animation.stop();
}

void Window::animationStep()
{
    const double step = ui->speed->value();
    if (step == 0 || m_animationTime > ui->timeIn->maximum()) {
        m_animation.stop();
        return;
    }
    display(m_animationTime);
    m_animationTime += step / kFramesPerSpeedUnit;
}

void Window::showInfo()
{
    const QString text = m_kinetic.describe(ui->timeIn->value());
    qDebug().noquote() << text;

    QMessageBox box(this);
    box.setWindowTitle(tr("Triangulation state"));
    box.setText(text.section(QLatin1Char('\n'), 0, 0));
    box.setInformativeText(tr("%1 %2").arg(QApplication::applicationName(),
                                           QApplication::applicationVersion()));
    box.setDetailedText(text);
    box.exec();
}
