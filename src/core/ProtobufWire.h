#pragma once
// Minimal protobuf wire-format reader (varint + length-delimited + fixed32/64).
// Enough for Insta360 ExtraMetadata / fileinfo_list.list; no protobuf dependency.
#include <QByteArray>
#include <QtEndian>
#include <optional>

namespace core {

class PbReader {
public:
    explicit PbReader(const QByteArray &b) : m_buf(b) {}

    bool atEnd() const { return m_pos >= m_buf.size(); }

    std::optional<quint64> varint() {
        quint64 v = 0; int shift = 0;
        while (m_pos < m_buf.size()) {
            auto c = static_cast<quint8>(m_buf[m_pos++]);
            v |= quint64(c & 0x7f) << shift;
            if (!(c & 0x80)) return v;
            shift += 7;
            if (shift > 63) break;
        }
        return std::nullopt;
    }

    struct Field { int number; int wire; quint64 num = 0; QByteArray bytes; };

    std::optional<Field> next() {
        auto key = varint();
        if (!key) return std::nullopt;
        Field f;
        f.number = int(*key >> 3);
        f.wire = int(*key & 7);
        switch (f.wire) {
        case 0: {
            auto v = varint();
            if (!v) return std::nullopt;
            f.num = *v;
            return f;
        }
        case 2: {
            auto n = varint();
            if (!n || m_pos + qint64(*n) > m_buf.size()) return std::nullopt;
            f.bytes = m_buf.mid(m_pos, int(*n));
            m_pos += int(*n);
            return f;
        }
        case 5:
            if (m_pos + 4 > m_buf.size()) return std::nullopt;
            f.num = qFromLittleEndian<quint32>(m_buf.constData() + m_pos);
            m_pos += 4;
            return f;
        case 1:
            if (m_pos + 8 > m_buf.size()) return std::nullopt;
            f.num = qFromLittleEndian<quint64>(m_buf.constData() + m_pos);
            m_pos += 8;
            return f;
        default:
            return std::nullopt;
        }
    }

private:
    QByteArray m_buf;
    qint64 m_pos = 0;
};

} // namespace core