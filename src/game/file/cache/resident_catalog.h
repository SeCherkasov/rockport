#pragma once
#include "game/file/bfile_records.h"

namespace nfs::file {
class ResidentFileCatalog {
public:
    static unsigned PathKey(const char* path);
    static void Register(ResidentImage* image);
    // Call after unlinking a resident image, before its allocation is released.
    static void Refresh();
    static ResidentFile* Find(const char* path);
};
}  // namespace nfs::file
