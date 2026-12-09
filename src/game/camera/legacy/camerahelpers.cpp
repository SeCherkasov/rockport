#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/interface_index_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/camera/actions/cd_action_drive.h"
#include "game/world/collision/world_connection_reference.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/camera/legacy/cdactiondrive.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/memory/pools/fast_memory.h"
#include "game/math/legacy/class_00894ba4.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
void NFS_THISCALL Release_46a6f0(void* self);
}  // namespace nfs::camera
namespace nfs::race {
void* NFS_THISCALL Construct_5d8660(void* self, unsigned count);
}  // namespace nfs::race


// Bodies of zCamera.obj that have no file of their own yet.

namespace nfs::camera {

}  // namespace nfs::camera

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::camera

namespace nfs::camera {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


}  // namespace nfs::camera

namespace nfs::camera {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0046AA50, 58 bytes. Lets go of the entry at +0x2E0: with `notify`
// set it is first handed to the object at +0x18 through its slot 8
// (thiscall, one word); the entry is cleared either way, and the world
// reference at +0x2C8 is set to 0 (0x007869C0, thiscall, `ret 0x4`).
// Thiscall, one stack word, `ret 0x4`.
using Notify46aa50Fn = void NFS_THISCALL(void* self, void* entry);

void NFS_THISCALL Release_46aa50(void* self, bool notify) {
    void* const entry = At<void*>(self, 0x2e0u);
    if (entry != nullptr) {
        if (notify) {
            void* const owner = &At<unsigned char>(self, 0x18u);
            Slot<Notify46aa50Fn>(owner, 0x8u)(owner, entry);
        }
        At<void*>(self, 0x2e0u) = nullptr;
    }
    reinterpret_cast<::nfs::world::WorldConnectionReference*>(&At<unsigned char>(self, 0x2c8u))->Rebind(0u);
}

}  // namespace nfs::camera

namespace nfs::camera {
// 0x0046D2C0, 17 bytes. The word at +0x4 of the record at +0x8, or 4
// without one. Thiscall, bare `ret`.
unsigned NFS_THISCALL Size_46d2c0(void* self) {
    void* const record = At<void*>(self, 0x8);
    if (record == nullptr) {
        return 4u;
    }
    return At<unsigned>(record, 0x4);
}

}  // namespace nfs::camera

namespace nfs::camera {
namespace {using AngleFn_46d5c0 = int(unsigned first, unsigned second);

}  // namespace

// 0x0046D5C0, 24 bytes. Table arctangent 0x0045DED0 of the argument over
// 0x417F5C2A (raw float bits pushed at 0x0046D5C4), answered as the low
// half-word doubled. Cdecl, `ret`.
unsigned Angle_46d5c0(unsigned value) {
    const int angle =
        ::nfs::CodeAt<AngleFn_46d5c0>(0x0045ded0u)(value, 0x417f5c2au);
    return static_cast<unsigned>(static_cast<unsigned short>(angle)) << 1;
}

}  // namespace nfs::camera

namespace nfs::camera {



}  // namespace nfs::camera

namespace nfs::camera {
// 0x0046E060, 37 bytes. Evaluates the callback at +0x10 (cdecl, one word,
// answer left in st(0)) on `argument` and passes its answer through at
// full width; with no callback answers [0x00890968]. Thiscall, one stack
// word, `ret 0x4`.
using Callback46e060Fn = long double(unsigned argument);

long double NFS_THISCALL Evaluate_46e060(void* self, unsigned argument) {
    Callback46e060Fn* const callback = At<Callback46e060Fn*>(self, 0x10u);
    if (callback == nullptr) {
        return NFS_OBJ(sharedFloatZero);
    }
    return callback(argument);
}

}  // namespace nfs::camera

namespace nfs::camera {
namespace {
// 0x0046E410, CurrentEntry: thiscall, bare `ret`.

}  // namespace

// 0x0046E6F0, 16 bytes. The word at +0x8 of the current entry (0x0046E410,
// on this same object), or 0 without one. Thiscall, bare `ret`.
unsigned NFS_THISCALL EntryValue_46e6f0(void* self) {
    void* const entry = static_cast<ICEManager*>(self)->CurrentRecord();
    if (entry == nullptr) {
        return 0u;
    }
    return At<unsigned>(entry, 0x8);
}

}  // namespace nfs::camera

namespace nfs::camera {

}  // namespace nfs::camera

namespace nfs::math {

void Class_00894BA4::Destroy() {
    auto& storage = static_cast<volatile Class_00894BA4&>(*this);
    const char* const buffer = storage.field_8;
    storage.field_0 = NFS_AT(cameraSampleBufferDispatch);
    memory::runtime::Release(const_cast<char*>(buffer));
    storage.field_0 = NFS_AT(sampleStorageBaseDispatch);
}

void NFS_THISCALL Class_00894BA4::DestroyEntry(Class_00894BA4* self) {
    self->Destroy();
}

Class_00894BA4* Class_00894BA4::DeleteIncoming(
    Class_00894BA4* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0u && Opaque(self) != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(Class_00894BA4), nullptr);
    }
    return self;
}

Class_00894BA4* NFS_THISCALL Class_00894BA4::DeleteEntry(Class_00894BA4*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteIncoming) : "memory");
}

}  // namespace nfs::math


namespace nfs::camera {
// 0x0046FB70, 17 bytes. The word at +0xC of record `index` (0x30 bytes
// each) of the table at 0x0092D848. Cdecl, one word, bare `ret`.
unsigned Value_46fb70(unsigned index) {
    return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count)) + index * 0x30u);
}

}  // namespace nfs::camera

namespace nfs::camera {

CameraDirectorAction* NFS_THISCALL CameraDirectorAction::Construct(CameraDirectorAction* self) {
    race::Construct_5d8660(self->interfaces, 0u);
    self->callbacks = reinterpret_cast<const CameraDirectorActionTable*>(NFS_AT(cameraDirectorActionDispatch));
    return self;
}

void* NFS_THISCALL CameraDirectorAction::DestroyEntry(CameraDirectorAction*) {
    // 4706D0 retains incoming EAX when the interface list is empty.
    asm volatile("movl $" NFS_ASM_AT(cameraDirectorActionDispatch, +0x0, 0x00894bac) ",(%%ecx)\n\t"
                 "addl $4,%%ecx\n\tjmp %P0"
                 : : "i"(&::nfs::stl::ReleaseFastEightByteVectorStorageWithReply) : "memory");
}

CameraDirectorAction* CameraDirectorAction::DeleteIncoming(
    CameraDirectorAction* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0u && Opaque(self) != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(CameraDirectorAction), nullptr);
    }
    return self;
}

CameraDirectorAction* NFS_THISCALL CameraDirectorAction::DeleteEntry(CameraDirectorAction*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteIncoming) : "memory");
}

}  // namespace nfs::camera




namespace nfs::camera {
// 0x00472400, 88 bytes. Slot 10 of 0x00895120. Forgets `target` in two
// places: the entry at +0x2C is cleared, and for the entry at +0x34 the
// owner 0x18 bytes below is told through 0x0046A6F0 (thiscall, no stack
// words), each when the entry and `target` are both null or both carry
// the same word +4. Thiscall, one stack word, `ret 0x4`.
using Drop472400Fn = void NFS_THISCALL(void* owner);

__attribute__((naked,noipa)) void NFS_THISCALL Forget_472400([[maybe_unused]] void* self, [[maybe_unused]] void* target) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tsubl $0x18,%%ecx\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&DriveForgetArguments));
}

}  // namespace nfs::camera

namespace nfs::camera {

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046AA50, nfs::camera::Release_46aa50);
NFS_DIAGNOSTIC_CODE(0x0046AA50, nfs::camera::Release_46aa50);
NFS_BIND_CODE(0x0046d2c0, nfs::camera::Size_46d2c0);
NFS_DIAGNOSTIC_CODE(0x0046d2c0, nfs::camera::Size_46d2c0);
NFS_BIND_CODE(0x0046d5c0, nfs::camera::Angle_46d5c0);
NFS_DIAGNOSTIC_CODE(0x0046d5c0, nfs::camera::Angle_46d5c0);
NFS_BIND_CODE(0x0046E060, nfs::camera::Evaluate_46e060);
NFS_DIAGNOSTIC_CODE(0x0046E060, nfs::camera::Evaluate_46e060);
NFS_BIND_CODE(0x0046e6f0, nfs::camera::EntryValue_46e6f0);
NFS_DIAGNOSTIC_CODE(0x0046e6f0, nfs::camera::EntryValue_46e6f0);
NFS_BIND_CODE(0x0046f690, nfs::math::Class_00894BA4::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0046f690, nfs::math::Class_00894BA4::DestroyEntry);
NFS_BIND_CODE(0x0046fb70, nfs::camera::Value_46fb70);
NFS_DIAGNOSTIC_CODE(0x0046fb70, nfs::camera::Value_46fb70);
NFS_BIND_CODE(0x004706b0, nfs::camera::CameraDirectorAction::Construct);
NFS_DIAGNOSTIC_CODE(0x004706b0, nfs::camera::CameraDirectorAction::Construct);
NFS_BIND_CODE(0x00472400, nfs::camera::Forget_472400);
NFS_DIAGNOSTIC_CODE(0x00472400, nfs::camera::Forget_472400);

NFS_BIND_CODE(0x0046f660, nfs::math::Class_00894BA4::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0046f660, nfs::math::Class_00894BA4::DeleteEntry);
NFS_BIND_CODE(0x004706d0, nfs::camera::CameraDirectorAction::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004706d0, nfs::camera::CameraDirectorAction::DestroyEntry);
NFS_BIND_CODE(0x004706e0, nfs::camera::CameraDirectorAction::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x004706e0, nfs::camera::CameraDirectorAction::DeleteEntry);
