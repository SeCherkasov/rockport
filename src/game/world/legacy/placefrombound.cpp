#include "game/camera/actions/cd_action_showcase.h"
#include "game/camera/actions/cd_action_ice.h"
#include "game/message/queues/actionqueue.h"
#include "game/world/collision/world_connection_reference.h"
#include "game/containers/linked_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
void NFS_THISCALL AquireCar_473fd0(void* self);
}  // namespace nfs::camera
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math
namespace nfs::race {
bool RacerOnCodedSide_47a590();
}  // namespace nfs::race
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::straight {
void* NFS_THISCALL ResetIdentity_46d500(void* self);
}  // namespace nfs::straight
namespace nfs::world {
}  // namespace nfs::world



// Construct, zCamera.obj.

// zCamera.obj bodies: camera actions and the movers they drive.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004854A0: borrow original S4/S8; the canonical owner carries EH6.
__attribute__((naked,noipa)) void* NFS_THISCALL Construct_4854a0(
    [[maybe_unused]] void* self, [[maybe_unused]] void* params, [[maybe_unused]] void* target) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
        : : [body] "i"(&::nfs::camera::ShowcaseConstructArguments));
}

// 0x004856E0: borrowed original S4/S8; canonical owner carries EH6.
__attribute__((naked,noipa)) void* NFS_THISCALL Construct_4856e0(
    [[maybe_unused]] void* self, [[maybe_unused]] void* params, [[maybe_unused]] void* target) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
        : : [body] "i"(&::nfs::camera::IceConstructArguments));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x004854a0, nfs::world::Construct_4854a0);
NFS_DIAGNOSTIC_CODE(0x004854a0, nfs::world::Construct_4854a0);
NFS_BIND_CODE(0x004856e0, nfs::world::Construct_4856e0);
NFS_DIAGNOSTIC_CODE(0x004856e0, nfs::world::Construct_4856e0);
