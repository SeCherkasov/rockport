#include "core/original_data/shared/text_tokens.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/search_operations.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::world {
bool NeedsSeperateTODStreamingFile_768c60(const char* name);
}  // namespace nfs::world



// Time-of-day streaming filename construction.

namespace nfs::world {
namespace {

// 0x00460C70 bStrCpy and 0x004647C0 bSPrintf.
using CopyFn = char*(char* destination, const char* source);
using FormatFn = int(char* destination, const char* format, ...);

// 0x00768C60 answers whether the platform keeps time-of-day streaming in a
// file of its own; 0x00768C40 gives the suffix for a time-of-day code.
using NeedsTODFn = bool(const char* platform);
using SuffixFn = const char*(int code);

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}


}  // namespace

// 0x0064B3B0, plain `ret` -- cdecl, three stack words.
//
// The destination gets the source copied into it first, unconditionally; on a
// platform that needs no separate file that is the whole body. Where it does,
// the suffix is written over the extension: both texts are searched for the
// '.' at 0x00893CE4, and the '%s%s' at 0x00893B40 puts the suffix and the tail
// of the *source* at the destination's own dot. The source keeps its dot
// because nothing wrote into it, which is why two searches are needed and not
// one.
//
// Neither dot is checked for null. The original does not check either, and the
// names it is given are the game's own.
void GetTODFilename(int code, const char* source, char* destination) {
    ::nfs::CodeAt<CopyFn>(0x00460c70u)(destination, source);
    if (!::nfs::Named<NeedsTODFn>(&::nfs::world::NeedsSeperateTODStreamingFile_768c60)(Text(NFS_AT(rdata_008A87A4)))) {
        return;
    }

    const char* const extension = Text(NFS_AT(dotSeparator));
    const char* const source_dot = str::FindSubstring(source, extension);
    char* const copied_dot = str::FindSubstring(destination, extension);
    const char* const suffix = ::nfs::CodeAt<SuffixFn>(0x00768c40u)(code);

    ::nfs::Named<FormatFn>(&::nfs::str::Format)(copied_dot, Text(NFS_AT(joinedNamesFormat)), suffix,
                                         source_dot);
}


}  // namespace nfs::world

NFS_BIND_CODE(0x0064b3b0, nfs::world::GetTODFilename);
NFS_DIAGNOSTIC_CODE(0x0064b3b0, nfs::world::GetTODFilename);
