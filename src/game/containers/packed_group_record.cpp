#include "game/containers/packed_group_image.h"
#include "core/hook.h"
#include "core/original.h"

// TakeFieldsNarrow, zFoundation.obj.

namespace nfs::containers {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x005C7ED0. The same shape with bit 1 forced on and bit 2 forced off, and the
// fourth word taken unconditionally.
void NFS_THISCALL PackedGroupImage::WriteFlatRecord(void* self, const void* source,
                                   unsigned payload) {
    const unsigned flags = At<unsigned>(source, 0x4);
    At<unsigned>(self, 0x0) = At<unsigned>(source, 0x0);

    unsigned held =
        ((At<unsigned>(self, 0x4) & 0xfffffffau) | (flags & 1u)) | 2u;
    At<unsigned>(self, 0x4) = held;
    held ^= (flags ^ held) & 0x8u;
    At<unsigned>(self, 0x4) = held;
    held ^= (flags ^ held) & 0x10u;
    At<unsigned>(self, 0x4) = held;
    held = flags ^ ((flags ^ held) & 0x1fu);
    At<unsigned>(self, 0x4) = held;

    At<unsigned>(self, 0x8) = At<unsigned>(source, 0x8);
    At<unsigned>(self, 0xc) = payload;
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x005c7ed0, nfs::containers::PackedGroupImage::WriteFlatRecord);
NFS_DIAGNOSTIC_CODE(0x005c7ed0, nfs::containers::PackedGroupImage::WriteFlatRecord);
