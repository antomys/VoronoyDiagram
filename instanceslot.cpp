#include "instanceslot.h"

#include <QCoreApplication>

InstanceSlot::InstanceSlot(const QString &directory, const QString &prefix, int maxSlots)
{
    if (maxSlots < 1)
        maxSlots = 1;
    const QDir dir(directory);
    for (int slot = 0; slot < maxSlots; ++slot) {
        auto lock = std::make_unique<QLockFile>(
            dir.filePath(QStringLiteral("%1-%2.lock").arg(prefix).arg(slot)));
        // The default stale time of 30 s would let a later instance take the lock of a long-running
        // one; only a lock whose owner process has exited may be taken over.
        lock->setStaleLockTime(0);
        // Fails if another live process holds the slot, or if the file cannot be created; either
        // way try the next slot.
        if (lock->tryLock(0)) {
            m_lock = std::move(lock);
            m_index = slot;
            return;
        }
    }
    m_index = static_cast<int>(QCoreApplication::applicationPid() % maxSlots);
}

InstanceSlot::~InstanceSlot() = default;
