#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/array/class_00890c10.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
}  // namespace nfs::ai
namespace nfs::attrib {
}  // namespace nfs::attrib
namespace nfs::world {
void NFS_THISCALL PublishUprightNormal_402690(void* self, float* result);
}  // namespace nfs::world



// AnyReady, Ask, Attach, Check and others, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00402690, WWorldPos::UNormal: thiscall, `ret 0x4`.
using UNormal4027d0Fn = void NFS_THISCALL(void* self, float* normal);

// 0x004027D0, 38 bytes. The up normal: with bit 0 of the byte +0x30 set,
// WWorldPos::UNormal (a tail jump); otherwise (0, 1, 0). Thiscall,
// `ret 0x4`.
void NFS_THISCALL UpNormal_4027d0(void* self, float* normal) {
    if ((At<unsigned char>(self, 0x30u) & 1u) != 0) {
        ::nfs::Named<UNormal4027d0Fn>(&::nfs::world::PublishUprightNormal_402690)(self, normal);
        return;
    }
    At<unsigned>(normal, 0x8u) = 0;
    At<unsigned>(normal, 0x0u) = 0;
    At<unsigned>(normal, 0x4u) = 0x3f800000u;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {// 0x006FBF80 Sim::Attachments::Attach and 0x006FC060 ::Detach: thiscall,
// one stack word, `ret 0x4`, answer in al.
using Attach402900Fn = unsigned char NFS_THISCALL(void* self, void* object);

}  // namespace

// 0x00402900, 17 bytes. With attachments at +0x18, attaches the object
// (0x006FBF80, a tail jump); without them, al = 0. Thiscall, one stack
// word, `ret 0x4`.
unsigned char NFS_THISCALL Attach_402900(void* self, void* object) {
    void* const attachments = At<void*>(self, 0x18);
    if (attachments == nullptr) {
        return 0;
    }
    return ::nfs::CodeAt<Attach402900Fn>(0x006fbf80u)(attachments, object);
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x004047A0, 16 bytes. Whether the segment in the word at +0x2DA lies in
// the cookie trail (0x007700B0, on this same object, flag 1). Thiscall,
// bare `ret`, answer in al.
unsigned char NFS_THISCALL IsInCookieTrail_4047a0(void* self) {
    const int segment = At<unsigned short>(self, 0x2da);
    return world::WRoadNav::IsSegmentInCookieTrail(
        static_cast<const world::WRoadNav*>(self), segment, 1);
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005FC560, GRaceParameters::GetIsEpicPursuitRace: thiscall, bare
// `ret`, al.

// 0x00404B20, 37 bytes. 1 when the race manager at 0x0091E000 has race
// parameters (+0x1968) and they are an epic pursuit, 0 otherwise -- the
// whole of eax on both exits. Cdecl, bare `ret`.
int IsEpicPursuit_404b20() {
    void* const manager = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (manager == nullptr) {
        return 0;
    }
    void* const parameters = At<void*>(manager, 0x1968u);
    if (parameters == nullptr) {
        return 0;
    }
    if ((reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->Read<unsigned char>(0x4393f69bu) != 0)) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00404E30, 55 bytes. Counting visitor: when the byte +0x04 is clear,
// or the vehicle answers true to slot +0x88, the vehicle's attribute
// instance (slot +0x48) is asked for its collection (0x00452430,
// thiscall); a match with the word +0x00 bumps the count at +0x08.
// Thiscall, `ret 0x4`.
using Test404e30Fn = bool NFS_THISCALL(void* self);
using Get404e30Fn = void* NFS_THISCALL(void* self);

void NFS_THISCALL Count_404e30(void* self, void* vehicle) {
    if (At<unsigned char>(self, 0x4) != 0 &&
        !Slot<Test404e30Fn>(vehicle, 0x88)(vehicle)) {
        return;
    }
    void* const instance = Slot<Get404e30Fn>(vehicle, 0x48)(vehicle);
    const unsigned key =
        ::nfs::attrib::HandleGetCollectionKey(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
    if (key == At<unsigned>(self, 0x0)) {
        ++At<int>(self, 0x8);
    }
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {

__attribute__((naked, noipa))
void NFS_THISCALL RestoreVehicleValidationProbe(array::Class_00890C10*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(vehicleQueryInterfaceTables)) : "memory");
}

__attribute__((naked, noipa))
array::Class_00890C10* NFS_THISCALL DeleteVehicleValidationProbe(array::Class_00890C10*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(vehicleQueryInterfaceTables), &memory::runtime::ReleaseUnspecified);
}

using TestFn = bool NFS_THISCALL(void* self);

}  // namespace

// 0x00404F90, 32 bytes. vtable 0x00890C10 slot 0. When the argument's slot
// +0x2C (thiscall, no stack words) says yes, set the byte +0x4 and answer
// false; otherwise answer true. thiscall, `ret 0x4`.
bool NFS_THISCALL Visit_404f90(void* self, void* item) {
    if (Slot<TestFn>(item, 0x2c)(item)) {
        At<unsigned char>(self, 0x4) = 1u;
        return false;
    }
    return true;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00406610, 17 bytes. As 0x00402900 with Detach (0x006FC060).
unsigned char NFS_THISCALL Detach_406610(void* self, void* object) {
    void* const attachments = At<void*>(self, 0x18);
    if (attachments == nullptr) {
        return 0;
    }
    return ::nfs::CodeAt<Attach402900Fn>(0x006fc060u)(attachments, object);
}

}  // namespace nfs::ai



namespace nfs::ai {
namespace {// Slot +0x8 of the subobject at +0x4C answers an object whose slots +0x30
// and +0x38 answer a mode word: thiscall, no stack words.
using Object407fd0Fn = void* NFS_THISCALL(void* self);
using Mode407fd0Fn = int NFS_THISCALL(void* self);

}  // namespace

// 0x00407FD0, 23 bytes. 1 when slot +0x30 of the object answered by slot
// +0x8 of the subobject at +0x4C answers 1, else 0. Thiscall, bare `ret`.
int NFS_THISCALL IsModeOne_407fd0(void* self) {
    void* const sub = static_cast<unsigned char*>(self) + 0x4c;
    void* const object = Slot<Object407fd0Fn>(sub, 0x8)(sub);
    return Slot<Mode407fd0Fn>(object, 0x30)(object) == 1 ? 1 : 0;
}

}  // namespace nfs::ai


namespace nfs::ai {
// 0x00408A70, 25 bytes. As 0x00407FD0 with slot +0x38 and the value 2.
int NFS_THISCALL IsModeTwo_408a70(void* self) {
    void* const sub = static_cast<unsigned char*>(self) + 0x4c;
    void* const object = Slot<Object407fd0Fn>(sub, 0x8)(sub);
    return Slot<Mode407fd0Fn>(object, 0x38)(object) == 2 ? 1 : 0;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00418090, 91 bytes. Whether two cells stand for the same place: both
// must be valid (byte +0x2C) and the other present. With the other's id
// at +0x1C set the ids are compared; without it the distance between the
// points at +0x10 (0x004100A0, cdecl, this cell first) must be below
// 0.1f (0x00890CD4; `test ah,0x5` + `jp` sends NaN to false).
// Thiscall, `ret 0x4`.
using Same418090DistanceFn = long double(const void* a, const void* b);

bool NFS_THISCALL IsSamePlace_418090(void* self, void* other) {
    if (other == nullptr || At<unsigned char>(other, 0x2c) == 0 ||
        At<unsigned char>(self, 0x2c) == 0) {
        return false;
    }
    const unsigned id = At<unsigned>(other, 0x1c);
    if (id != 0) {
        return id == At<unsigned>(self, 0x1c);
    }
    const long double distance = ::nfs::CodeAt<Same418090DistanceFn>(0x004100a0u)(
        static_cast<unsigned char*>(self) + 0x10,
        static_cast<unsigned char*>(other) + 0x10);
    return distance < NFS_OBJ(earlySharedFloat0p1);
}

__attribute__((naked, noipa)) bool NFS_THISCALL IsPursuitTarget(void*, void*) {
    asm volatile("mov 0x74(%%ecx),%%ecx\n\tjmp %P0" :: "i"(&IsSamePlace_418090));
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0041F840, 70 bytes. Walks the ring at +0xD4 (head is a sentinel,
// the bound re-read each step at 0x0041F872); answers true at the first
// member whose object (+0x08) answers true to both slot +0x8C and slot
// +0x90. Thiscall, bare `ret`.
using Test41f840Fn = bool NFS_THISCALL(void* self);

bool NFS_THISCALL AnyReady_41f840(void* self) {
    void* node = At<void*>(At<void*>(self, 0xd4), 0x0);
    while (node != At<void*>(self, 0xd4)) {
        void* const object = At<void*>(node, 0x8);
        if (Slot<Test41f840Fn>(object, 0x8c)(object) &&
            Slot<Test41f840Fn>(object, 0x90)(object)) {
            return true;
        }
        node = At<void*>(node, 0x0);
    }
    return false;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
unsigned char* Bytes_404e30(void* base) {
    return static_cast<unsigned char*>(base);
}

}  // namespace

// 0x00432920, 54 bytes. Swaps the watched object at +0x28: a different
// `next` first detaches the current one from the part at this-0x1C (slot
// +0x0C) and clears the field, then attaches `next` (slot +0x08) and
// stores it. Thiscall, `ret 0x4`.
using Link432920Fn = void NFS_THISCALL(void* self, void* object);

void NFS_THISCALL Watch_432920(void* self, void* next) {
    void* const current = At<void*>(self, 0x28);
    if (current == next) {
        return;
    }
    void* const part = Bytes_404e30(self) - 0x1c;
    if (current != nullptr) {
        Slot<Link432920Fn>(part, 0xc)(part, current);
        At<void*>(self, 0x28) = nullptr;
    }
    Slot<Link432920Fn>(part, 0x8)(part, next);
    At<void*>(self, 0x28) = next;
}

}  // namespace nfs::ai



NFS_BIND_CODE(0x004027d0, nfs::ai::UpNormal_4027d0);
NFS_DIAGNOSTIC_CODE(0x004027d0, nfs::ai::UpNormal_4027d0);
NFS_BIND_CODE(0x00402900, nfs::ai::Attach_402900);
NFS_DIAGNOSTIC_CODE(0x00402900, nfs::ai::Attach_402900);
NFS_BIND_CODE(0x004047a0, nfs::ai::IsInCookieTrail_4047a0);
NFS_DIAGNOSTIC_CODE(0x004047a0, nfs::ai::IsInCookieTrail_4047a0);
NFS_BIND_CODE(0x00404b20, nfs::ai::IsEpicPursuit_404b20);
NFS_DIAGNOSTIC_CODE(0x00404b20, nfs::ai::IsEpicPursuit_404b20);
NFS_BIND_CODE(0x00404e30, nfs::ai::Count_404e30);
NFS_DIAGNOSTIC_CODE(0x00404e30, nfs::ai::Count_404e30);
NFS_BIND_CODE(0x00404f90, nfs::ai::Visit_404f90);
NFS_DIAGNOSTIC_CODE(0x00404f90, nfs::ai::Visit_404f90);
NFS_BIND_CODE(0x00406610, nfs::ai::Detach_406610);
NFS_DIAGNOSTIC_CODE(0x00406610, nfs::ai::Detach_406610);
NFS_BIND_CODE(0x00407fd0, nfs::ai::IsModeOne_407fd0);
NFS_DIAGNOSTIC_CODE(0x00407fd0, nfs::ai::IsModeOne_407fd0);
NFS_BIND_CODE(0x00408a70, nfs::ai::IsModeTwo_408a70);
NFS_DIAGNOSTIC_CODE(0x00408a70, nfs::ai::IsModeTwo_408a70);
NFS_BIND_CODE(0x00418090, nfs::ai::IsSamePlace_418090);
NFS_DIAGNOSTIC_CODE(0x00418090, nfs::ai::IsSamePlace_418090);
NFS_BIND_CODE(0x004198d0, nfs::ai::IsPursuitTarget);
NFS_DIAGNOSTIC_CODE(0x004198d0, nfs::ai::IsPursuitTarget);
NFS_BIND_CODE(0x0041f840, nfs::ai::AnyReady_41f840);
NFS_DIAGNOSTIC_CODE(0x0041f840, nfs::ai::AnyReady_41f840);
NFS_BIND_CODE(0x00432920, nfs::ai::Watch_432920);
NFS_DIAGNOSTIC_CODE(0x00432920, nfs::ai::Watch_432920);
NFS_BIND_CODE(0x00404f80, nfs::ai::RestoreVehicleValidationProbe);
NFS_DIAGNOSTIC_CODE(0x00404f80, nfs::ai::RestoreVehicleValidationProbe);
NFS_BIND_CODE(0x00404fb0, nfs::ai::DeleteVehicleValidationProbe);
NFS_DIAGNOSTIC_CODE(0x00404fb0, nfs::ai::DeleteVehicleValidationProbe);

namespace nfs::ai {

unsigned char NFS_THISCALL AttachAIVehicleObjectFromInterface(void* face, void* object) {
    return Attach_402900(static_cast<char*>(face) - 0x0c, object);
}

}  // namespace nfs::ai

namespace nfs::ai {

unsigned char NFS_THISCALL DetachAIVehicleObjectFromInterface(void* face, void* object) {
    return Detach_406610(static_cast<char*>(face) - 0x0c, object);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0040fdc0, nfs::ai::AttachAIVehicleObjectFromInterface);
NFS_DIAGNOSTIC_CODE(0x0040fdc0, nfs::ai::AttachAIVehicleObjectFromInterface);
NFS_BIND_CODE(0x0040fdd0, nfs::ai::DetachAIVehicleObjectFromInterface);
NFS_DIAGNOSTIC_CODE(0x0040fdd0, nfs::ai::DetachAIVehicleObjectFromInterface);

namespace nfs::ai {

struct VehicleAIFace;

// IVehicleAI is at +0x4c; its slot +0x6c returns the opaque region at +0x5c.
__attribute__((naked, noipa))
unsigned char* NFS_THISCALL AddressVehicleAIRegion5C(VehicleAIFace*) {
    constexpr auto offset = offsetof(AIVehicle, unk_5c) - offsetof(AIVehicle, pad_4c);
    static_assert(offset == 0x10);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" : : "i"(offset) : "eax");
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadAIVehicleWord9C(const AIVehicle* vehicle) {
    // The virtual entry reads the status byte together with the adjacent
    // three bytes. Keep the complete reply even though C++ names only AL.
    static_assert(offsetof(AIVehicle, pad_9d) == 0x9d);
    unsigned word;
    __builtin_memcpy(&word, reinterpret_cast<const unsigned char*>(vehicle) +
                         offsetof(AIVehicle, field_9c), sizeof word);
    return word;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00431d50, nfs::ai::ReadAIVehicleWord9C);
NFS_DIAGNOSTIC_CODE(0x00431d50, nfs::ai::ReadAIVehicleWord9C);

NFS_BIND_CODE(0x00431c20, nfs::ai::AddressVehicleAIRegion5C);
NFS_DIAGNOSTIC_CODE(0x00431c20, nfs::ai::AddressVehicleAIRegion5C);
