#include "CardIndexReader.h"
#include "ProtobufWire.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>

namespace core {

static QDateTime parseCreationTime(quint64 v) {
    // YYYYMMDDHHMMSS integer, NOT epoch (verified on real card).
    const QString s = QString::number(v);
    if (s.size() != 14) return {};
    return QDateTime::fromString(s, QStringLiteral("yyyyMMddHHmmss"));
}

static void parseVector2(const QByteArray &b, int &w, int &h) {
    PbReader r(b);
    while (auto f = r.next()) {
        if (f->wire == 0 && f->number == 1) w = int(f->num);
        else if (f->wire == 0 && f->number == 2) h = int(f->num);
    }
}

static IndexMeta parseMeta(const QByteArray &b) {
    IndexMeta m;
    PbReader r(b);
    while (auto f = r.next()) {
        switch (f->number) {
        case 2: if (f->wire == 2) m.model = QString::fromUtf8(f->bytes); break;
        case 3: if (f->wire == 2) m.firmware = QString::fromUtf8(f->bytes); break;
        case 7: if (f->wire == 0) m.creationTime = parseCreationTime(f->num); break;
        case 10: if (f->wire == 0) m.totalTimeSec = int(f->num); break;
        case 19: if (f->wire == 2) parseVector2(f->bytes, m.width, m.height); break;
        case 20: if (f->wire == 0) m.fps = int(f->num); break;
        case 26: {
            if (f->wire != 2) break;
            PbReader g(f->bytes);
            while (auto gf = g.next()) {
                switch (gf->number) {
                case 1: m.groupType = int(gf->num); break;
                case 2: m.groupIndex = int(gf->num); break;
                case 3: m.identify = QString::fromUtf8(gf->bytes); break;
                case 4: m.groupTotal = int(gf->num); break;
                }
            }
            break;
        }
        case 44: if (f->wire == 2) parseVector2(f->bytes, m.width, m.height); break;
        }
    }
    m.valid = !m.model.isEmpty();
    return m;
}

bool CardIndexReader::exists(const QString &cardRoot) {
    return QFileInfo::exists(indexPath(cardRoot));
}

QString CardIndexReader::indexPath(const QString &cardRoot) {
    return QDir(cardRoot).filePath(QStringLiteral("DCIM/fileinfo_list.list"));
}

QHash<QString, IndexMeta> CardIndexReader::read(const QString &cardRoot) {
    QFile f(indexPath(cardRoot));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return parse(f.readAll(), cardRoot);
}

QHash<QString, IndexMeta> CardIndexReader::parse(const QByteArray &data, const QString &cardRoot) {
    QHash<QString, IndexMeta> out;
    PbReader r(data);
    while (auto f = r.next()) {
        if (f->number != 1 || f->wire != 2) continue;   // repeated Entry
        PbReader e(f->bytes);
        QString path;
        QByteArray meta;
        while (auto ef = e.next()) {
            if (ef->number == 1 && ef->wire == 2) path = QString::fromUtf8(ef->bytes);
            else if (ef->number == 2 && ef->wire == 2) meta = ef->bytes;
        }
        if (path.isEmpty() || meta.isEmpty()) continue;
        IndexMeta m = parseMeta(meta);
        if (!m.valid) continue;
        const QString abs = QDir::cleanPath(cardRoot + path);
        out.insert(abs, m);
    }
    return out;
}

} // namespace core