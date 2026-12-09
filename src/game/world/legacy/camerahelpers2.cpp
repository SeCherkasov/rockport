#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/camera/actions/cd_action_drive.h"
#include "game/message/queues/actionqueue.h"
#include "game/world/collision/world_connection_reference.h"
#include "game/containers/linked_list.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);;
using CopyMatrix4x4_444fe0Fn = void(void* destination, const void* source);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::camera {
void NFS_THISCALL AquireCar_4725d0(void* self);
}  // namespace nfs::camera
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Construct, Progress, Reset, zCamera.obj.

// zCamera.obj: an ICE camera track's playback progress.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


}  // namespace

}  // namespace nfs::world

namespace nfs::world {
// 0x00480CE0, 63 bytes. Clears the word at 0x0091102C, runs 0x0047CC50
// (cdecl, no arguments), then walks the three 0x70-byte records whose
// list heads sit at 0x00919694..0x00919774: a head that is not empty
// (neither itself nor null) names a node 4 bytes before it, told its
// vtable slot +0x34 (thiscall, no stack words). Every null test of the
// original is kept. Cdecl, bare `ret`.
using Reset480ce0SlotFn = void NFS_THISCALL(void* self);

void Reset_480ce0() {
    ::nfs::camera::CameraServerLookupComplete() = 0;
    ::nfs::camera::ResetCameraDirectors();
    unsigned char* const end = ::nfs::OpaqueAt(NFS_ADDR(NFS_OBJ(bss_00919730, .field_44)));
    for (unsigned char* head = ::nfs::OpaqueAt(NFS_AT(bss_00919650, __builtin_offsetof(::nfs::copy::Bss_00919650, field_44))); head <= end;
         head += 0x70) {
        if (::nfs::Opaque(head - 0x44) == nullptr) {
            continue;
        }
        unsigned char* const link = static_cast<unsigned char*>(reinterpret_cast<::nfs::render::SceneView*>(head - 0x44)->firstCameraMover);
        if (link == head || link == nullptr) {
            continue;
        }
        unsigned char* const node = link - 4;
        if (node == nullptr) {
            continue;
        }
        Slot<Reset480ce0SlotFn>(node, 0x34)(node);
    }
}

}  // namespace nfs::world

// zCamera.obj: a camera driving action's constructor.

namespace nfs::world {
// 0x00484C20: original two-word span; the canonical owner carries EH8.
__attribute__((naked,noipa)) void* NFS_THISCALL Construct_484c20([[maybe_unused]] void* self, [[maybe_unused]] void* params, [[maybe_unused]] void* owner) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
        : : [body] "i"(&::nfs::camera::DriveConstructArguments));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00480ce0, nfs::world::Reset_480ce0);
NFS_DIAGNOSTIC_CODE(0x00480ce0, nfs::world::Reset_480ce0);
NFS_BIND_CODE(0x00484c20, nfs::world::Construct_484c20);
NFS_DIAGNOSTIC_CODE(0x00484c20, nfs::world::Construct_484c20);
