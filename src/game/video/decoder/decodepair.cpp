#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
int DecodeRawBit_806f9d(void* self);
}  // namespace nfs::sweep44



// DecodePair, EA library unit 16.

namespace nfs::video {
// 0x00807239, 67 bytes. Decodes two raw bits from the coder at +0x150
// (0x00806F9D, first one high) and maps the pair 0..3 through a switch to
// 0, 2, 3, 4. cdecl, ret.
using RawBit807239Fn = int(void* coder);

int DecodePair_807239(void* self) {
    void* const coder = static_cast<unsigned char*>(self) + 0x150;
    const int high = ::nfs::Named<RawBit807239Fn>(&::nfs::sweep44::DecodeRawBit_806f9d)(coder) * 2;
    const int pair = high + ::nfs::Named<RawBit807239Fn>(&::nfs::sweep44::DecodeRawBit_806f9d)(coder);
    switch (pair) {
    case 1:
        return 2;
    case 2:
        return 3;
    case 3:
        return 4;
    default:
        return 0;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00807239, nfs::video::DecodePair_807239);
NFS_DIAGNOSTIC_CODE(0x00807239, nfs::video::DecodePair_807239);
