#pragma once

namespace nfs::net {

class RecordTextFormatter {
public:
    // Six original cdecl words. stamped is the raw32 name-address word,
    // also tested for zero before appending the separator.
    static int Format(char* text, int room, int stamped,
                      const unsigned char* record, int length, const char* format);
};

}  // namespace nfs::net
