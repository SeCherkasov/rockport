#pragma once

#include "core/opaque.h"

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#endif

namespace nfs::str::format {

inline constexpr int kFirstPrintfCharacter = 0x20;
inline constexpr int kLastPrintfCharacter = 0x78;
inline constexpr int kPrintfStateCount = 8;

// One byte table serves two lookup layouts: the character's class occupies
// the low nibble; the class/state transition occupies the high nibble.
struct PrintfParseTable {
    signed char cells[kLastPrintfCharacter - kFirstPrintfCharacter + 1];
    unsigned char reserved[3];
};
static_assert(sizeof(PrintfParseTable) == 0x5c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const PrintfParseTable printfParseTable __asm__("printfParseTable");
#endif

inline const signed char* PrintfParseCells() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return ::nfs::Opaque(&printfParseTable.cells[0]);
#else
    return ::nfs::OpaqueAt<const signed char>(NFS_AT(rdata_008BCC50));
#endif
}

inline int NextPrintfParseState(int character, int state) {
    const int characterClass =
        (character >= kFirstPrintfCharacter && character <= kLastPrintfCharacter)
        ? PrintfParseCells()[character - kFirstPrintfCharacter] & 0xf : 0;
    return PrintfParseCells()[characterClass * kPrintfStateCount + state] >> 4;
}

}  // namespace nfs::str::format
