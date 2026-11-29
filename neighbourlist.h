#ifndef NEIGHBOURLIST_H
#define NEIGHBOURLIST_H

#include <QVector>
#include <QtGlobal>

// Delaunay neighbours of one site in cyclic angular order.
//
// Sites have only a handful of neighbours, so a flat vector beats a linked list plus index map.
// QVector is implicitly shared: copying a whole triangulation snapshot is cheap, and only the
// lists that are modified afterwards are actually duplicated.
class NeighbourList
{
public:
    int size() const { return static_cast<int>(m_items.size()); }
    bool isEmpty() const { return m_items.isEmpty(); }
    const QVector<int> &items() const { return m_items; }
    bool contains(int site) const { return m_items.contains(site); }

    // Neighbour after / before site in cyclic order, or -1 when site is not in the list, which
    // means the triangulation is inconsistent (asserted in debug builds).
    int next(int site) const { return neighbour(site, 1); }
    int previous(int site) const { return neighbour(site, size() - 1); }

    void append(int site)
    {
        if (!contains(site))
            m_items.append(site);
    }

    // Insert site next to anchor. Return false, leaving the list unchanged, when anchor is not in
    // a non-empty list. Inserting a site that is already present does nothing.
    bool insertAfter(int site, int anchor) { return insertAt(site, anchor, 1); }
    bool insertBefore(int site, int anchor) { return insertAt(site, anchor, 0); }
    // Return false when site was not in the list.
    bool remove(int site) { return m_items.removeOne(site); }

private:
    int indexOf(int site) const { return static_cast<int>(m_items.indexOf(site)); }

    int neighbour(int site, int offset) const
    {
        const int index = indexOf(site);
        Q_ASSERT_X(index >= 0, "NeighbourList", "site is not in the neighbour list");
        if (index < 0)
            return -1;
        return m_items[(index + offset) % size()];
    }

    bool insertAt(int site, int anchor, int offset)
    {
        if (contains(site))
            return true;
        if (isEmpty()) {
            m_items.append(site);
            return true;
        }
        const int index = indexOf(anchor);
        Q_ASSERT_X(index >= 0, "NeighbourList", "anchor is not in the neighbour list");
        if (index < 0)
            return false;
        m_items.insert(index + offset, site);
        return true;
    }

    QVector<int> m_items;
};

#endif // NEIGHBOURLIST_H
