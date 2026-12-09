#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// MakeMixedEntry, zMain.obj.

namespace nfs::message {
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

// 0x00627700. Two words, two halves, a byte and a last word.
void NFS_THISCALL MakeMixedEntry(void* self, unsigned first, unsigned second,
                                 unsigned short third, unsigned short fourth,
                                 unsigned char flag, unsigned last) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = second;
    At<unsigned char>(self, 0x8) = flag;
    At<unsigned short>(self, 0xa) = third;
    At<unsigned short>(self, 0xc) = fourth;
    At<unsigned>(self, 0x10) = last;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00627700, nfs::message::MakeMixedEntry);
NFS_DIAGNOSTIC_CODE(0x00627700, nfs::message::MakeMixedEntry);
