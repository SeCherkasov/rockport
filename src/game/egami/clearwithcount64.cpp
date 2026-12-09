#include "game/egami/image_descriptor.h"
#include "core/hook.h"

namespace nfs::egami {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0xBC bytes cleared with one field left standing: +0x84 keeps the count 0x40,
// which is the only thing in here that is not zero. The original clears
// +0x00..+0x80 with thirty-three stores and +0x94..+0xBC with a rep stos, and
// writes +0x88..+0x90 out of order around them; the order does not matter, the
// exception at +0x84 does.
unsigned NFS_THISCALL ImageDescriptor::ResetStorage(void* self) {
    for (unsigned offset = 0x00; offset <= 0x80; offset += 4) {
        At<unsigned>(self, offset) = 0;
    }
    At<unsigned>(self, 0x84) = 0x40;
    At<unsigned>(self, 0x88) = 0;
    At<unsigned>(self, 0x8c) = 0;
    At<unsigned>(self, 0x90) = 0;
    for (unsigned offset = 0x94; offset < 0x94 + 0xb * 4; offset += 4) {
        At<unsigned>(self, offset) = 0;
    }
    return 0;
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007e9a90, nfs::egami::ImageDescriptor::ResetStorage);
NFS_DIAGNOSTIC_CODE(0x007e9a90, nfs::egami::ImageDescriptor::ResetStorage);
