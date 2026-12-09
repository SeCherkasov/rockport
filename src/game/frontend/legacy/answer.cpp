#include "game/render/models/scene_model.h"
#include "game/frontend/flow/content_mode.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL ShowRide_5a3b60(void* self);
void* FieldOfNamed_591e90(const char* name);
void* NFS_THISCALL AppendThenSetField_573960(void* self, void* item);
}  // namespace nfs::frontend
namespace nfs::init {
void* NFS_THISCALL Construct_621e80(void* self, unsigned value);
}  // namespace nfs::init
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl
namespace nfs::str {
void NFS_THISCALL GatherPassFlags_7a9090(void* self, const char* name);
}  // namespace nfs::str
namespace nfs::sweep08 {
}  // namespace nfs::sweep08


// Bodies of EA library unit 03 that have no file of their own yet.

namespace nfs::frontend {

// 0x007A4110, 37 bytes. Vtable 0x008B7B3C slot 5. Passes self (ecx is
// kept) and both words to 0x00573C00 (thiscall, ret 0x8) and discards its
// answer; answers 5 for the key 0x480C9A58 and the second word otherwise.
// thiscall, ret 0x8.
using Base7a4110Fn = int NFS_THISCALL(void* self, unsigned key, int value);

int NFS_THISCALL Answer_7a4110(void* self, unsigned key, int value) {
    ::nfs::CodeAt<Base7a4110Fn>(0x00573c00u)(self, key, value);
    return key == 0x480c9a58u ? 5 : value;
}
namespace {

// 0x005FBA70 GRaceParameters::GetEventID -- thiscall, no stack words.
// 0x00460D20 bStrCmp / 0x00460DD0 bStrICmp -- cdecl, two stack words.
using Compare7a4590Fn = int(const char* left, const char* right);

bool SameEvent7a4590(void* race, unsigned name, unsigned compare) {
    const char* const id = static_cast<const char*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(race)->EventID());
    return ::nfs::CodeAt<Compare7a4590Fn>(compare)(
               id, reinterpret_cast<const char*>(name)) == 0;
}

}  // namespace

// 0x007A4590, 234 bytes. Whether the race is allowed in the current mode
// (0x0056E2B0). Mode 1: true when its event id (0x005FBA70) equals one of
// 0x008B7314, 0x008B730C, 0x008B7304, 0x008B72FC, 0x008B72F4 (bStrCmp).
// Otherwise the mode is asked again; any mode but 2 answers true, mode 2
// is true for 0x008B72FC or 0x008B72EC (bStrICmp). stdcall (ecx is not
// read), `ret 0x4`.
bool NFS_STDCALL Allowed_7a4590(void* race) {
    if (::nfs::frontend::ContentMode::Current() == 1) {
        return SameEvent7a4590(race, NFS_AT(rdata_008B7314), CodeAddress(0x00460d20u)) ||
               SameEvent7a4590(race, NFS_AT(rdata_008B730C), CodeAddress(0x00460d20u)) ||
               SameEvent7a4590(race, NFS_AT(rdata_008B7304), CodeAddress(0x00460d20u)) ||
               SameEvent7a4590(race, NFS_AT(rdata_008B72FC), CodeAddress(0x00460d20u)) ||
               SameEvent7a4590(race, NFS_AT(rdata_008B72F4), CodeAddress(0x00460d20u));
    }
    if (::nfs::frontend::ContentMode::Current() != 2) {
        return true;
    }
    return SameEvent7a4590(race, NFS_AT(rdata_008B72FC), CodeAddress(0x00460dd0u)) ||
           SameEvent7a4590(race, NFS_AT(rdata_008B72EC), CodeAddress(0x00460dd0u));
}
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007A4A40, 48 bytes. Answers false when the flag byte at +0x1C is set,
// and otherwise whether the code at +0x10 is outside the set the byte table
// 0x007A4A78 sends to 0x007A4A64: 0x4C..0x53, 0x5B, 0x63..0x73, 0x7B and
// 0x83..0x87. stdcall, ret 0x4.
bool NFS_THISCALL Accepts_7a4a40(void* /*self*/, const void* item) {
    if (At<unsigned char>(const_cast<void*>(item), 0x1c) != 0) {
        return false;
    }
    switch (At<unsigned>(const_cast<void*>(item), 0x10)) {
    case 0x4c: case 0x4d: case 0x4e: case 0x4f:
    case 0x50: case 0x51: case 0x52: case 0x53:
    case 0x5b:
    case 0x63: case 0x64: case 0x65: case 0x66: case 0x67:
    case 0x68: case 0x69: case 0x6a: case 0x6b: case 0x6c:
    case 0x6d: case 0x6e: case 0x6f: case 0x70: case 0x71:
    case 0x72: case 0x73:
    case 0x7b:
    case 0x83: case 0x84: case 0x85: case 0x86: case 0x87:
        return false;
    default:
        return true;
    }
}
// 0x007A6F70, 92 bytes (vtable 0x008B8054 slot 12). Looks for the entry
// whose record key (+0x18, then +0xC) equals the key at +0xC of the
// argument, among the count of the ring at +0x230 (0x0045D3A0, thiscall,
// with 0) entries of the scroller at +0x220 (0x00588250, thiscall, `ret
// 0x4`). On a hit the record goes to +0x218 and the answer is this+0x1CC;
// else 0. Thiscall, `ret 0x4`.


namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A92B0, 70 bytes. Releases the element array at +0x10, whose count
// sits in the word before it: 0x007C8F50 runs the element destructor
// 0x00410D30 over it with stride 0x18, and 0x00652B10 (cdecl) frees the
// block from its count word. Then +0x10, +0, +4 and +8 are cleared.
// thiscall, ret.
void NFS_THISCALL Clear_7a92b0(void* self) {
    void* const array = At<void*>(self, 0x10);
    if (array != nullptr) {
        void* const block = static_cast<unsigned char*>(array) - 4;
        ::nfs::array::DestroyElements(
            array, 0x18u, *static_cast<int*>(block),
            &::nfs::render::SceneModel::ReleaseStorage);
        ::nfs::memory::runtime::Release(block);
    }
    At<void*>(self, 0x10) = nullptr;
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
}
namespace {

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x007A9620, 147 bytes. When the package named at 0x0089B2C8 has its
// object (0x00591E90, cdecl), a 0xC-byte fade-off event is taken from the
// bump allocator (0x00627400, cdecl) and built with 0x014035FB when that
// gave memory (0x00621E80, thiscall, `ret 0x4`); the pass list at +0x38
// is cleared (0x007A92B0) and refilled from 0x008B750C (0x007A9090,
// thiscall, `ret 0x4`), the poses applied with 1 (0x007A94C0, thiscall,
// `ret 0x4`) and the object at +0x4C told slot +0x8 with 0. Cdecl, no
// arguments, bare `ret`; FuncInfo 0x008E6B98.
using Find7a9620Fn = void*(const char* name);
using Alloc7a9620Fn = void*(unsigned size);
using Fade7a9620Fn = void* NFS_THISCALL(void* self, unsigned value);
using Clear7a9620Fn = void NFS_THISCALL(void* self);
using Gather7a9620Fn = void NFS_THISCALL(void* self, const char* name);
using Apply7a9620Fn = void NFS_THISCALL(void* self, unsigned apply);
using Notify7a9620Fn = void NFS_THISCALL(void* self, unsigned value);

void Refresh_7a9620() {
    unsigned char* const found =
        static_cast<unsigned char*>(::nfs::Named<Find7a9620Fn>(&::nfs::frontend::FieldOfNamed_591e90)(reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8))));
    if (found == nullptr) {
        return;
    }
    void* const event = ::nfs::Named<Alloc7a9620Fn>(&::nfs::memory::BumpAllocate)(0xcu);
    if (event != nullptr) {
        ::nfs::Named<Fade7a9620Fn>(&::nfs::init::Construct_621e80)(event, 0x014035fbu);
    }
    ::nfs::Named<Clear7a9620Fn>(&::nfs::frontend::Clear_7a92b0)(found + 0x38);
    ::nfs::Named<Gather7a9620Fn>(&::nfs::str::GatherPassFlags_7a9090)(
        found + 0x38, reinterpret_cast<const char*>(NFS_AT(rdata_008B750C)));
    ::nfs::CodeAt<Apply7a9620Fn>(0x007a94c0u)(found, 1u);
    void* const target = At<void*>(found, 0x4c);
    Slot<Notify7a9620Fn>(target, 0x8)(target, 0u);
}
// 0x007A9D60, 63 bytes. Sets the word +0x574 of the object at +0x34 and,
// unless bit 2 of +0x12C of 0x0091CF90 is set, applies the angle poses
// (0x007A94C0 with 1), calls slot +0x8 of the object at +0x4C with 0 and
// sets the byte +0x58. The argument is not read. thiscall, ret 0x4.
using ApplyPoses7a9d60Fn = void NFS_THISCALL(void* self, unsigned char apply);
using Notify7a9d60Fn = void NFS_THISCALL(void* self, int value);

void NFS_THISCALL Activate_7a9d60(void* self, unsigned) {
    auto* const obj = static_cast<GarageMainScreen*>(self);
    At<unsigned>(obj->unk_34, 0x574) = 1u;
    if (((At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) >> 2) & 1u) != 0u) {
        return;
    }
    ::nfs::CodeAt<ApplyPoses7a9d60Fn>(0x007a94c0u)(self, 1u);
    void* const listener = obj->poseController;
    Slot<Notify7a9d60Fn>(listener, 0x8)(listener, 0);
    obj->posesPending = 1u;
}
// 0x007AA450, 78 bytes. Destructor: stores the vtable 0x008B7580, deletes
// the object at +0x18 through its slot 0 with flag 1 when there is one,
// and stores the base vtable 0x0089C22C. The exception frame is not
// reproduced. thiscall, ret.
using Delete7aa450Fn = void NFS_THISCALL(void* self, int flags);

void NFS_THISCALL Destroy_7aa450(void* self) {
    At<unsigned>(self, 0) = NFS_AT(rdata_008B7518, 0x68);
    void* const owned = At<void*>(self, 0x18);
    if (owned != nullptr) {
        Slot<Delete7aa450Fn>(owned, 0)(owned, 1);
    }
    At<unsigned>(self, 0) = NFS_AT(rdata_0089B890, 0x99c);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a4110, nfs::frontend::Answer_7a4110);
NFS_DIAGNOSTIC_CODE(0x007a4110, nfs::frontend::Answer_7a4110);
NFS_BIND_CODE(0x007a4590, nfs::frontend::Allowed_7a4590);
NFS_DIAGNOSTIC_CODE(0x007a4590, nfs::frontend::Allowed_7a4590);
NFS_BIND_CODE(0x007a4a40, nfs::frontend::Accepts_7a4a40);
NFS_DIAGNOSTIC_CODE(0x007a4a40, nfs::frontend::Accepts_7a4a40);
NFS_BIND_CODE(0x007a92b0, nfs::frontend::Clear_7a92b0);
NFS_DIAGNOSTIC_CODE(0x007a92b0, nfs::frontend::Clear_7a92b0);
NFS_BIND_CODE(0x007a9620, nfs::frontend::Refresh_7a9620);
NFS_DIAGNOSTIC_CODE(0x007a9620, nfs::frontend::Refresh_7a9620);
NFS_BIND_CODE(0x007a9d60, nfs::frontend::Activate_7a9d60);
NFS_DIAGNOSTIC_CODE(0x007a9d60, nfs::frontend::Activate_7a9d60);
NFS_BIND_CODE(0x007aa450, nfs::frontend::Destroy_7aa450);
NFS_DIAGNOSTIC_CODE(0x007aa450, nfs::frontend::Destroy_7aa450);
NFS_BIND_CODE(0x007aa430,
            nfs::memory::DeleteOwnedStorage<0x007aa430,
                &nfs::frontend::Destroy_7aa450>);
NFS_DIAGNOSTIC_CODE(0x007aa430,
            nfs::memory::DeleteOwnedStorage<0x007aa430,
                &nfs::frontend::Destroy_7aa450>);
