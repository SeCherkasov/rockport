#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::dead {
unsigned char NFS_THISCALL AskExport_457890(void* self, int index);
}  // namespace nfs::dead



// ChunkImage queries over its exports.

namespace nfs::file {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00457950, 46 bytes. Nothing in the image refers to it. True as soon as
// one export below the count at +0x34 (read again each step, unsigned) is
// in use by 0x00457890 (thiscall, `ret 0x4`, answer in al); false
// otherwise. Thiscall, bare `ret`, answer in al.
unsigned char NFS_THISCALL IsInUse_457950(void* self) {
    for (unsigned index = 0; index < At<unsigned>(self, 0x34); ++index) {
        if (::nfs::dead::AskExport_457890(self, static_cast<int>(index)) != 0) {
            return 1;
        }
    }
    return 0;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00457950, nfs::file::IsInUse_457950);
NFS_DIAGNOSTIC_CODE(0x00457950, nfs::file::IsInUse_457950);
