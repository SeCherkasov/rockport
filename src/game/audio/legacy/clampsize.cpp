#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// ClampSize, EA library unit 20.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008225BD, 36 bytes. Clamps the halfword at +0xE into [0x800, 0x2000]
// (unsigned compares, jbe/jae). eax keeps the argument on every path.
// cdecl, `ret`.
void* ClampSize_8225bd(void* record) {
    const unsigned short value = At<unsigned short>(record, 0xe);
    if (value > 0x2000u) {
        At<unsigned short>(record, 0xe) = 0x2000u;
    } else if (value < 0x800u) {
        At<unsigned short>(record, 0xe) = 0x800u;
    }
    return record;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008225bd, nfs::audio::ClampSize_8225bd);
NFS_DIAGNOSTIC_CODE(0x008225bd, nfs::audio::ClampSize_8225bd);
