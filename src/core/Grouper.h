#pragma once
#include "MediaModel.h"

namespace core {

struct GroupOptions {
    int gapThresholdSec = 180;   // fallback rule only; identify wins when present
};

class Grouper {
public:
    // files: scanned media; index: card-level index metadata by absolute path (may be empty).
    static QList<Recording> group(const QList<MediaFile> &files,
                                  const QHash<QString, IndexMeta> &index,
                                  const GroupOptions &opt = {});
};

} // namespace core