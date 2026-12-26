#pragma once
#include "MediaModel.h"

namespace core {

// Global recording time <-> (segment, local time) mapping. Pure in-memory, no merging.
class VirtualTimeline {
public:
    VirtualTimeline() = default;
    explicit VirtualTimeline(const Recording &rec) : m_rec(rec) {}

    struct Location { int segment = -1; qint64 localMs = 0; };

    Location locate(qint64 globalMs) const {
        if (m_rec.segments.isEmpty()) return {};
        globalMs = qBound<qint64>(0, globalMs, m_rec.totalMs);
        for (int i = 0; i < m_rec.segments.size(); ++i) {
            const Segment &s = m_rec.segments[i];
            if (globalMs < s.startOffsetMs + s.durationMs || i == m_rec.segments.size() - 1)
                return { i, qBound<qint64>(0, globalMs - s.startOffsetMs, s.durationMs) };
        }
        return {};
    }

    qint64 globalOf(int segment, qint64 localMs) const {
        if (segment < 0 || segment >= m_rec.segments.size()) return 0;
        return m_rec.segments[segment].startOffsetMs + localMs;
    }

    qint64 totalMs() const { return m_rec.totalMs; }
    const Recording &recording() const { return m_rec; }

private:
    Recording m_rec;
};

} // namespace core