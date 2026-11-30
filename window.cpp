#include "window.h"
#include "scopedwaitcursor.h"
#include "ui_window.h"

#include <QApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QMessageBox>
#include <QScreen>

#include <algorithm>
#include <utility>

namespace {
constexpr int kFrameIntervalMs = 10;
// Each frame advances the time by speed / kFramesPerSpeedUnit.
constexpr double kFramesPerSpeedUnit = 10.0;
constexpr int kMinCascadeSteps = 3;
constexpr int kMaxCascadeSteps = 8;
// Title bar and borders, which the frame has once the window is shown but not yet before.
constexpr QSize kFrameAllowance(16, 48);
} // namespace

Window::Window(std::vector<Point> sites, std::uint32_t seed, int instance, QWidget *parent)
    : QMainWindow(parent),
      ui(std::make_unique<Ui::Window>()),
      m_seed(seed),
      m_instance(std::max(instance, 1))
{
    ui->setupUi(this);
    setWindowTitle(tr("Moving Voronoi Diagram %1 \u2014 seed %2 (#%3)")
                       .arg(QApplication::applicationVersion())
                       .arg(m_seed)
                       .arg(m_instance));
    placeOnScreen();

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

QPoint Window::cascadePosition(int index, const QRect &available, const QSize &frameSize)
{
    const int slackX = available.width() - frameSize.width();
    const int slackY = available.height() - frameSize.height();
    const int fitting = std::min(slackX, slackY) / kCascadeStep + 1;
    const int steps = std::clamp(fitting, kMinCascadeSteps, kMaxCascadeSteps);
    const int step = ((index % steps) + steps) % steps;
    const int run = (steps - 1) * kCascadeStep;
    const int startX = std::max(0, (slackX - run) / 2);
    const int startY = std::max(0, (slackY - run) / 2);
    return available.topLeft() + QPoint(startX + step * kCascadeStep, startY + step * kCascadeStep);
}

void Window::placeOnScreen()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    const QRect available = screen ? screen->availableGeometry() : QRect(0, 0, 1280, 720);
    const QSize frame = frameSize().expandedTo(size() + kFrameAllowance);
    move(cascadePosition(m_instance - 1, available, frame));
}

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
    QElapsedTimer timer;
    timer.start();
    int computed = 0;
    {
        // Restored even if advance() throws.
        const ScopedWaitCursor waitCursor;
        while (m_kinetic.advance())
            ++computed;
    }
    const double seconds = static_cast<double>(timer.elapsed()) / 1000.0;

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
    if (m_infoBox) {
        m_infoBox->raise();
        m_infoBox->activateWindow();
        return;
    }

    // The diagram must not drift under the dialog: its text describes the state at this time and the
    // Stop button is unreachable while the dialog is open. Resume afterwards if it was running.
    const bool wasRunning = m_animation.isActive();
    m_animation.stop();

    const QString text = m_kinetic.describe(ui->timeIn->value());
    qDebug().noquote() << text;

    auto *box = new QMessageBox(this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowTitle(tr("Triangulation state"));
    box->setText(text.section(QLatin1Char('\n'), 0, 0));
    box->setInformativeText(tr("%1 %2").arg(QApplication::applicationName(),
                                            QApplication::applicationVersion()));
    box->setDetailedText(text);
    // Window-modal and non-blocking: only this window is blocked, not the other windows of the
    // process, and no nested event loop runs.
    box->setWindowModality(Qt::WindowModal);
    m_infoBox = box;
    connect(box, &QDialog::finished, this, [this, wasRunning] {
        if (wasRunning)
            m_animation.start();
    });
    box->open();
}
