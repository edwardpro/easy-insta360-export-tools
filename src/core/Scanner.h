#pragma once
#include "MediaModel.h"

namespace core {

class Scanner {
public:
    // Parses an Insta360 filename; returns false if not matching.
    // Accepts both VID_date_time_LL_NNN (X series) and VID_date_time_NNN (Ace/GO).
    static bool parseFileName(const QString &fileName, MediaFile &out);

    // Recursively scans a directory (all CameraNN dirs included, nothing hardcoded).
    static QList<MediaFile> scanDir(const QString &root, int maxDepth = 4);

    static QString ffmpegBinary();
    static QString ffprobeBinary();
};

} // namespace core