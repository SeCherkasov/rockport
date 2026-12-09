#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// The display name of a speaker configuration. Nothing calls the body and
// no table holds it; it is placed in audio by what it answers -- the nine
// output layouts of the sound library, from "Mono" to "Dolby ProLogic
// II". Belongs near audio/setupspeakerlayout.cpp.

namespace nfs::audio {

// 0x0081B40C, 124 bytes (the jump table at 0x0081B488 follows it). For a
// layout 0..8 (`cmp eax,0x8; ja`, so unsigned) stores the address of its
// name into `*name` and answers 0; any other layout answers -5 and leaves
// `*name` alone. The names, in case order: 0x008C5BE0 "Mono", 0x008C5BD8
// "Stereo", 0x008C5BD4 "4.0", 0x008C5BD0 "5.1", 0x008C5BC8 "DTS 4.0",
// 0x008C5BC0 "DTS 5.1", 0x008C5BAC "Dolby Digital 5.1", 0x008C5B9C
// "Dolby ProLogic", 0x008C5B88 "Dolby ProLogic II". Every case goes
// through ::nfs::Opaque so the switch stays a switch over the original's
// literals instead of becoming a table of our own. Cdecl, two words,
// `ebp` frame, bare `ret`.
int SpeakerLayoutName_81b40c(unsigned layout, const char** name) {
    unsigned address;
    switch (layout) {
    case 0:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5BE0));
        break;
    case 1:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5BD8));
        break;
    case 2:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5BC8, 0xc));
        break;
    case 3:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5BC8, 0x8));
        break;
    case 4:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5BC8));
        break;
    case 5:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5BC0));
        break;
    case 6:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5BAC));
        break;
    case 7:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5B9C));
        break;
    case 8:
        address = ::nfs::Opaque(NFS_AT(rdata_008C5B88));
        break;
    default:
        return -5;
    }
    *name = reinterpret_cast<const char*>(address);
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081b40c, nfs::audio::SpeakerLayoutName_81b40c);
NFS_DIAGNOSTIC_CODE(0x0081b40c, nfs::audio::SpeakerLayoutName_81b40c);
