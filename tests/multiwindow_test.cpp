// Several Window objects in one process, as several instances of the application show them.
// Runs on the offscreen platform (QT_QPA_PLATFORM=offscreen) where CTest sets it.

#include "scopedwaitcursor.h"
#include "scene.h"
#include "window.h"

#include <QApplication>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QtTest>

#include <memory>
#include <set>
#include <stdexcept>

namespace {

std::unique_ptr<Window> makeWindow(std::uint32_t seed, int instance)
{
    return std::make_unique<Window>(scene::randomSites(seed), seed, instance);
}

template <typename T>
T *child(Window &window, const char *name)
{
    T *widget = window.findChild<T *>(QString::fromLatin1(name));
    Q_ASSERT(widget);
    return widget;
}

void click(Window &window, const char *button)
{
    child<QPushButton>(window, button)->click();
}

double timeOf(Window &window)
{
    return child<QDoubleSpinBox>(window, "timeIn")->value();
}

QString statusOf(Window &window)
{
    return child<QStatusBar>(window, "statusBar")->currentMessage();
}

// Speed 20 advances the time by 2 per 10 ms frame.
void setFastSpeed(Window &window)
{
    child<QDoubleSpinBox>(window, "speed")->setValue(20.0);
}

void deleteClosedDialogs()
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

} // namespace

class MultiWindowTest : public QObject
{
    Q_OBJECT

private slots:
    void titlesDifferAndShowSeedAndInstance();
    void windowsCascadeInsteadOfStacking();
    void cascadePositionStaysOnScreen();
    void cascadePositionHandlesSmallAndOffsetScreens();
    void startStopUpdateAreIndependent();
    void closingOneWindowLeavesTheOtherRunning();
    void infoPausesAndResumesTheAnimation();
    void infoLeavesAStoppedAnimationStopped();
    void infoIsWindowModalAndNotDuplicated();
    void waitCursorIsRestored();
    void computeEventsRestoresTheCursor();
};

void MultiWindowTest::titlesDifferAndShowSeedAndInstance()
{
    QApplication::setApplicationVersion(QStringLiteral("9.9.9"));
    auto a = makeWindow(0, 1);
    auto b = makeWindow(0, 2);
    auto c = makeWindow(123, 3);
    QVERIFY(a->windowTitle() != b->windowTitle());
    QVERIFY(b->windowTitle() != c->windowTitle());
    QVERIFY2(a->windowTitle().contains(QStringLiteral("9.9.9")), qPrintable(a->windowTitle()));
    QVERIFY2(a->windowTitle().contains(QStringLiteral("seed 0")), qPrintable(a->windowTitle()));
    QVERIFY2(b->windowTitle().contains(QStringLiteral("(#2)")), qPrintable(b->windowTitle()));
    QVERIFY2(c->windowTitle().contains(QStringLiteral("seed 123 (#3)")),
             qPrintable(c->windowTitle()));
    QCOMPARE(c->seed(), 123u);
    QCOMPARE(c->instance(), 3);
}

void MultiWindowTest::windowsCascadeInsteadOfStacking()
{
    auto a = makeWindow(0, 1);
    auto b = makeWindow(0, 2);
    auto c = makeWindow(0, 3);
    QCOMPARE(a->size(), b->size());
    QVERIFY(a->pos() != b->pos());
    QCOMPARE(b->pos() - a->pos(), QPoint(Window::kCascadeStep, Window::kCascadeStep));
    QCOMPARE(c->pos() - b->pos(), QPoint(Window::kCascadeStep, Window::kCascadeStep));

    // The same instance number always opens at the same place.
    auto again = makeWindow(5, 2);
    QCOMPARE(again->pos(), b->pos());

    a->show();
    b->show();
    QVERIFY(QTest::qWaitForWindowExposed(a.get()));
    QVERIFY(QTest::qWaitForWindowExposed(b.get()));
    QVERIFY(a->isVisible() && b->isVisible());
}

void MultiWindowTest::cascadePositionStaysOnScreen()
{
    const QRect screen(0, 0, 1920, 1040);
    const QSize frame(936, 768);
    std::set<std::pair<int, int>> seen;
    for (int index = 0; index < 8; ++index) {
        const QPoint p = Window::cascadePosition(index, screen, frame);
        QVERIFY2(screen.contains(QRect(p, frame)), qPrintable(QStringLiteral("index %1").arg(index)));
        seen.insert({p.x(), p.y()});
        if (index > 0) {
            QCOMPARE(p - Window::cascadePosition(index - 1, screen, frame),
                     QPoint(Window::kCascadeStep, Window::kCascadeStep));
        }
    }
    QCOMPARE(int(seen.size()), 8);
    // Then it starts over, also for negative indices, and never leaves the screen.
    QCOMPARE(Window::cascadePosition(8, screen, frame), Window::cascadePosition(0, screen, frame));
    QCOMPARE(Window::cascadePosition(1000, screen, frame), Window::cascadePosition(1000 % 8, screen, frame));
    QVERIFY(screen.contains(QRect(Window::cascadePosition(-3, screen, frame), frame)));
}

void MultiWindowTest::cascadePositionHandlesSmallAndOffsetScreens()
{
    // A window larger than the screen: three distinct positions, top-left corner on screen.
    const QRect small(0, 0, 800, 560);
    const QSize frame(936, 768);
    std::set<std::pair<int, int>> seen;
    for (int index = 0; index < 3; ++index) {
        const QPoint p = Window::cascadePosition(index, small, frame);
        QVERIFY(small.contains(p));
        seen.insert({p.x(), p.y()});
    }
    QCOMPARE(int(seen.size()), 3);
    QCOMPARE(Window::cascadePosition(3, small, frame), Window::cascadePosition(0, small, frame));

    // Screens whose origin is not (0, 0): a second monitor to the left and above the first.
    for (const QRect &screen : {QRect(-1920, -200, 1920, 1040), QRect(1920, 30, 1600, 900)}) {
        for (int index = 0; index < 10; ++index) {
            const QPoint p = Window::cascadePosition(index, screen, QSize(700, 500));
            QVERIFY2(screen.contains(QRect(p, QSize(700, 500))),
                     qPrintable(QStringLiteral("index %1").arg(index)));
        }
    }
}

void MultiWindowTest::startStopUpdateAreIndependent()
{
    auto a = makeWindow(0, 1);
    auto b = makeWindow(1, 2);
    a->show();
    b->show();
    setFastSpeed(*a);
    setFastSpeed(*b);
    QCOMPARE(timeOf(*a), 0.0);
    QCOMPARE(timeOf(*b), 0.0);

    // Start on A: only A runs.
    click(*a, "startButton");
    QVERIFY(a->isAnimating());
    QVERIFY(!b->isAnimating());
    QTest::qWait(150);
    QVERIFY(timeOf(*a) > 0.0);
    QCOMPARE(timeOf(*b), 0.0);

    // Start on B as well, then Stop on A: A stays where it is, B keeps running.
    click(*b, "startButton");
    QVERIFY(b->isAnimating());
    click(*a, "stopButton");
    QVERIFY(!a->isAnimating());
    QVERIFY(b->isAnimating());
    const double stoppedAt = timeOf(*a);
    const double bBefore = timeOf(*b);
    QTest::qWait(150);
    QCOMPARE(timeOf(*a), stoppedAt);
    QVERIFY(timeOf(*b) > bBefore);

    // Update on B changes B's status bar only.
    QVERIFY(statusOf(*a).isEmpty());
    click(*b, "updateButton");
    QVERIFY2(statusOf(*b).startsWith(QStringLiteral("Computed")), qPrintable(statusOf(*b)));
    QVERIFY(statusOf(*a).isEmpty());
    QVERIFY(!a->isAnimating());

    // Stop on B leaves A alone, and Start on A resumes from A's own time.
    click(*b, "stopButton");
    QVERIFY(!b->isAnimating());
    click(*a, "startButton");
    QVERIFY(a->isAnimating());
    QVERIFY(!b->isAnimating());
    QTest::qWait(100);
    QVERIFY(timeOf(*a) > stoppedAt);
    QVERIFY(!QApplication::overrideCursor());
}

void MultiWindowTest::closingOneWindowLeavesTheOtherRunning()
{
    auto a = makeWindow(0, 1);
    auto b = makeWindow(0, 2);
    a->show();
    b->show();
    setFastSpeed(*a);
    setFastSpeed(*b);
    click(*a, "startButton");
    click(*b, "startButton");
    QTest::qWait(50);
    a.reset();
    const double before = timeOf(*b);
    QTest::qWait(100);
    QVERIFY(b->isAnimating());
    QVERIFY(timeOf(*b) > before);
}

void MultiWindowTest::infoPausesAndResumesTheAnimation()
{
    auto a = makeWindow(0, 1);
    auto b = makeWindow(0, 2);
    a->show();
    b->show();
    setFastSpeed(*a);
    setFastSpeed(*b);
    click(*a, "startButton");
    click(*b, "startButton");
    QTest::qWait(60);
    QVERIFY(a->isAnimating());

    click(*a, "infoButton");
    QMessageBox *box = a->findChild<QMessageBox *>();
    QVERIFY(box);
    QVERIFY(box->isVisible());
    // A is paused: its time stays where it was while the dialog is open; B keeps running.
    QVERIFY(!a->isAnimating());
    const double pausedAt = timeOf(*a);
    const double bBefore = timeOf(*b);
    QTest::qWait(120);
    QCOMPARE(timeOf(*a), pausedAt);
    QVERIFY(b->isAnimating());
    QVERIFY(timeOf(*b) > bBefore);

    // Closing the dialog resumes A from the time it was paused at.
    box->accept();
    deleteClosedDialogs();
    QVERIFY(a->isAnimating());
    QTest::qWait(100);
    QVERIFY(timeOf(*a) > pausedAt);
    QVERIFY(!a->findChild<QMessageBox *>());
}

void MultiWindowTest::infoLeavesAStoppedAnimationStopped()
{
    auto a = makeWindow(0, 1);
    a->show();
    QVERIFY(!a->isAnimating());
    click(*a, "infoButton");
    QMessageBox *box = a->findChild<QMessageBox *>();
    QVERIFY(box);
    QVERIFY(!a->isAnimating());
    box->reject();
    deleteClosedDialogs();
    QVERIFY(!a->isAnimating());
    QTest::qWait(50);
    QCOMPARE(timeOf(*a), 0.0);
}

void MultiWindowTest::infoIsWindowModalAndNotDuplicated()
{
    auto a = makeWindow(0, 1);
    a->show();
    click(*a, "infoButton");
    QMessageBox *box = a->findChild<QMessageBox *>();
    QVERIFY(box);
    QCOMPARE(box->windowModality(), Qt::WindowModal);
    QVERIFY(box->parentWidget() == a.get());

    // A second click while the dialog is open does not open another one.
    click(*a, "infoButton");
    QCOMPARE(a->findChildren<QMessageBox *>().size(), 1);
    box->accept();
    deleteClosedDialogs();

    // Destroying the window with the dialog open (and the animation paused) is safe.
    click(*a, "startButton");
    click(*a, "infoButton");
    QVERIFY(a->findChild<QMessageBox *>());
    a.reset();
    QTest::qWait(30);
}

void MultiWindowTest::waitCursorIsRestored()
{
    QVERIFY(!QGuiApplication::overrideCursor());
    {
        const ScopedWaitCursor outer;
        QVERIFY(QGuiApplication::overrideCursor());
        QCOMPARE(QGuiApplication::overrideCursor()->shape(), Qt::WaitCursor);
        {
            const ScopedWaitCursor inner;
        }
        QVERIFY(QGuiApplication::overrideCursor());
    }
    QVERIFY(!QGuiApplication::overrideCursor());

    // Also when the guarded code throws.
    try {
        const ScopedWaitCursor guard;
        throw std::runtime_error("boom");
    } catch (const std::runtime_error &) {
    }
    QVERIFY(!QGuiApplication::overrideCursor());
}

void MultiWindowTest::computeEventsRestoresTheCursor()
{
    auto a = makeWindow(0, 1);
    a->show();
    click(*a, "updateButton");
    QVERIFY(!QGuiApplication::overrideCursor());
    QVERIFY(statusOf(*a).startsWith(QStringLiteral("Computed")));
}

QTEST_MAIN(MultiWindowTest)
#include "multiwindow_test.moc"
