#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Record_580550(void* self, int row, unsigned second, unsigned third, unsigned fourth, unsigned fifth, void* run);
}  // namespace nfs::frontend



// zFe2.obj: next to frontend/racerrecords.cpp. Nothing in the image refers
// to the body below.

namespace nfs::frontend {

// 0x00580550 (frontend/racerrecords.cpp, Record_580550): thiscall, six
// words, `ret 0x18`.
using Record58fcf0Fn = void NFS_THISCALL(void* self, int row, unsigned second,
                                         unsigned third, unsigned fourth,
                                         unsigned fifth, void* run);

// 0x0058FCF0, 11 bytes. Relay to 0x00580550 on this+0x90E0 (tail jump).
// Thiscall, `ret 0x18`.
void NFS_THISCALL Record_58fcf0(void* self, int row, unsigned second,
                                unsigned third, unsigned fourth,
                                unsigned fifth, void* run) {
    ::nfs::Named<Record58fcf0Fn>(&::nfs::frontend::Record_580550)(
        static_cast<unsigned char*>(self) + 0x90e0, row, second, third,
        fourth, fifth, run);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058fcf0, nfs::frontend::Record_58fcf0);
NFS_DIAGNOSTIC_CODE(0x0058fcf0, nfs::frontend::Record_58fcf0);
