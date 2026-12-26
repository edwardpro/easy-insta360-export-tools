#pragma once
#include "MediaModel.h"
#include <QHash>

namespace core {

// Parses DCIM/fileinfo_list.list — the camera-maintained card-level media index.
// Keyed by absolute file path (cardRoot + entry path).
class CardIndexReader {
public:
    static bool exists(const QString &cardRoot);
    static QString indexPath(const QString &cardRoot);
    // Returns empty map on missing/corrupt file (caller falls back).
    static QHash<QString, IndexMeta> read(const QString &cardRoot);
    static QHash<QString, IndexMeta> parse(const QByteArray &data, const QString &cardRoot);
};

} // namespace core