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

    int next(int site) const
    {
        Q_ASSERT(!isEmpty());
        return m_items[(position(site) + 1) % size()];
    }

    int previous(int site) const
    {
        Q_ASSERT(!isEmpty());
        return m_items[(position(site) + size() - 1) % size()];
    }

    void append(int site)
    {
        if (!contains(site))
            m_items.append(site);
    }

    void insertAfter(int site, int anchor) { insertAt(site, anchor, 1); }
    void insertBefore(int site, int anchor) { insertAt(site, anchor, 0); }
    void remove(int site) { m_items.removeOne(site); }

private:
    // Index of a site; a missing site falls back to the first entry instead of corrupting state.
    int position(int site) const
    {
        const int index = static_cast<int>(m_items.indexOf(site));
        return index < 0 ? 0 : index;
    }

    void insertAt(int site, int anchor, int offset)
    {
        if (contains(site))
            return;
        if (isEmpty())
            m_items.append(site);
        else
            m_items.insert(position(anchor) + offset, site);
    }

    QVector<int> m_items;
};

#endif // NEIGHBOURLIST_H
