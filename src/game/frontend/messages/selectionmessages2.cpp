#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// The widget-to-record index that frontend/selectionmessages.cpp asks
// (IndexOfWidget, through OriginalAt -- to become CodeAt once this is in).

namespace nfs::frontend {

// 0x007A7580, 68 bytes. Maps a widget hash to a record index: the six
// hashes from 0xCDA0A66B up (the word plus 0x325F5995 at most 5) answer
// 0 to 5 by their distance from it -- the first through the default of
// the MSVC jump table at 0x007A75C4 -- and anything else 0. `this` is
// never read. thiscall, one stack word, `ret 0x4`.
int NFS_THISCALL IndexOfWidget_7a7580(void* self, unsigned hash) {
    (void)self;
    const unsigned index = hash + 0x325f5995u;
    if (index > 5u) {
        return 0;
    }
    return static_cast<int>(index);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a7580, nfs::frontend::IndexOfWidget_7a7580);
NFS_DIAGNOSTIC_CODE(0x007a7580, nfs::frontend::IndexOfWidget_7a7580);
