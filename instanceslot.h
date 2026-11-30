#ifndef INSTANCESLOT_H
#define INSTANCESLOT_H

#include <QDir>
#include <QLockFile>
#include <QString>

#include <memory>

// Numbers the running instances of the application (separate processes) so that each one can open
// its window at its own cascade position and show its own number.
//
// Instance k holds the lock file <directory>/<prefix>-k.lock for as long as the object lives; a new
// process takes the lowest slot that is free, so a slot freed by a closed instance is reused. The
// lock is released in the destructor. If the process dies, the next instance finds a lock file whose
// owner process is gone (QLockFile checks the PID) and takes it over. Lock files are taken with
// O_EXCL / exclusive CreateFile, so two processes starting at the same moment never get the same
// slot. If no slot can be locked (all ${maxSlots} are held, or the directory is not writable), the
// index falls back to the process ID modulo maxSlots and nothing is held: the window is still
// offset, only possibly at the same place as another instance. Nothing here can fail or throw.
class InstanceSlot
{
public:
    static constexpr int kDefaultMaxSlots = 64;

    explicit InstanceSlot(const QString &directory = QDir::tempPath(),
                          const QString &prefix = QStringLiteral("VoronoyDiagram-instance"),
                          int maxSlots = kDefaultMaxSlots);
    ~InstanceSlot();

    InstanceSlot(const InstanceSlot &) = delete;
    InstanceSlot &operator=(const InstanceSlot &) = delete;

    // Zero-based slot of this instance, in [0, maxSlots).
    int index() const { return m_index; }
    // False if the index is only the process-ID fallback.
    bool isLocked() const { return m_lock != nullptr; }

private:
    std::unique_ptr<QLockFile> m_lock;
    int m_index = 0;
};

#endif // INSTANCESLOT_H
