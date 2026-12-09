#include "core/hook.h"
#include "core/preserve.h"
#include "core/original.h"

namespace nfs::file {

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

// 0x0045CBA0. A header built from a record: the kind fixed at two, five fields
// taken across with the two middle words crossed over, and the size at +0x00
// which is the payload plus the header, or the header alone when the payload
// is counted negative.
void NFS_THISCALL MakeHeader(void* self, const void* record, int payload) {
    At<unsigned char>(self, 0x2) = 2;
    At<unsigned char>(self, 0x3) = At<unsigned char>(record, 0x3);
    At<unsigned>(self, 0x4) = At<unsigned>(record, 0x8);
    At<unsigned>(self, 0x8) = At<unsigned>(record, 0x4);
    At<unsigned>(self, 0x10) = At<unsigned>(record, 0x10);
    At<unsigned>(self, 0x14) = At<unsigned>(record, 0x14);
    At<unsigned short>(self, 0x18) = static_cast<unsigned short>(payload);
    At<unsigned short>(self, 0x1a) = At<unsigned short>(record, 0x1a);
    At<unsigned short>(self, 0x0) = payload < 0
        ? 0x1cu
        : static_cast<unsigned short>(payload + 0x1c);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0045cba0, nfs::file::MakeHeader);
NFS_DIAGNOSTIC_CODE(0x0045cba0, nfs::file::MakeHeader);
