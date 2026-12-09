#include "game/attrib/vaults/gameplay_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race



// TrackInteger, zAI.obj.

namespace nfs::ai {
// 0x00404C40, 21 bytes. GManager::TrackValue (0x005EDA20, on this same
// object) with the integer turned into a float (`fild`, `fstp DWORD`).
// Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL TrackInteger_404c40(void* self, const char* name,
                                      int value) {
    static_cast<::nfs::attrib::GameplayManager*>(self)->TrackValue(name, static_cast<float>(value));
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00404c40, nfs::ai::TrackInteger_404c40);
NFS_DIAGNOSTIC_CODE(0x00404c40, nfs::ai::TrackInteger_404c40);
