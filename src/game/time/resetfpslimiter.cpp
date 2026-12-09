#include "game/time/legacy_frame_limit.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/time/original_data/objects.h"

// ResetFPSLimiter, zMisc.obj.

namespace nfs::time {
namespace {
template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00653FE0, plain `ret` -- cdecl, no arguments. The four bytes travel as
// bytes, which is why they are written through the word store: the cell is
// read as a float by the leaf below and as a word here.
void ResetFPSLimiter() {
    ::nfs::StoreWordAt(NFS_AT(legacyFrameLimiterInterval), Global<const float>(NFS_AT(legacyFrameLimiterResetInterval)));
}

}  // namespace nfs::time

NFS_BIND_CODE(0x00653fe0, nfs::time::ResetFPSLimiter);
NFS_DIAGNOSTIC_CODE(0x00653fe0, nfs::time::ResetFPSLimiter);
// 0x00887060 is the same body byte for byte -- MSVC instantiated it twice.
NFS_BIND_CODE(0x00887060, nfs::time::ResetFPSLimiter);
NFS_DIAGNOSTIC_CODE(0x00887060, nfs::time::ResetFPSLimiter);
