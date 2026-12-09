#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/carcustomizemanager.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep47 {
int Classify_672f50(void* owner);
}  // namespace nfs::sweep47



// IsInductionOne, EA library unit 04.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007AFAE0, 124 bytes. Asks whether the car of this screen's record has
// induction type 1: a 0x14-byte pvehicle instance is built on the frame
// from the key at [[this+0x4]+0x8] (0x004E4EA0, thiscall, `ret 0xc`, with
// two zero words), slot 5 is set to level 1 (0x00678AD0, cdecl), the type
// is read (0x00672F50, cdecl), the instance is released (0x0045A430,
// thiscall) and the answer is `type == 1` in al (`dec; neg; sbb; inc` at
// 0x007AFB32). Thiscall, bare `ret`; FuncInfo 0x008E6FD0.
struct Instance7afae0 {
    unsigned words[5];
};
static_assert(sizeof(Instance7afae0) == 0x14);
using Level7afae0Fn = bool(void* handle, unsigned slot, int level);
using Type7afae0Fn = int(void* handle);

bool NFS_THISCALL IsInductionOne_7afae0(void* self) {
    auto* const ccm = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    Instance7afae0 instance;
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&instance), At<unsigned>(ccm->field_4, 0x8));
    ::nfs::CodeAt<Level7afae0Fn>(0x00678ad0u)(&instance, 5u, 1);
    const int type = ::nfs::Named<Type7afae0Fn>(&::nfs::sweep47::Classify_672f50)(&instance);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&instance));
    return type == 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007afae0, nfs::frontend::IsInductionOne_7afae0);
NFS_DIAGNOSTIC_CODE(0x007afae0, nfs::frontend::IsInductionOne_7afae0);
