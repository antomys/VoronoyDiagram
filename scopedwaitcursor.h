#ifndef SCOPEDWAITCURSOR_H
#define SCOPEDWAITCURSOR_H

#include <QCursor>
#include <QGuiApplication>

// Shows the wait cursor for the lifetime of the object. The override cursor is process-wide, so it
// must be restored even if the guarded code throws or returns early; otherwise the wait cursor stays
// on every window of the process.
class ScopedWaitCursor
{
public:
    ScopedWaitCursor() { QGuiApplication::setOverrideCursor(QCursor(Qt::WaitCursor)); }
    ~ScopedWaitCursor() { QGuiApplication::restoreOverrideCursor(); }

    ScopedWaitCursor(const ScopedWaitCursor &) = delete;
    ScopedWaitCursor &operator=(const ScopedWaitCursor &) = delete;
};

#endif // SCOPEDWAITCURSOR_H
