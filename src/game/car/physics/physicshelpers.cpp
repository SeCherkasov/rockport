#include "game/runtime/flow/manager.h"
#include "game/car/original_data/split_record_addresses.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/transforms/identity_transform.h"
#include "game/init/loader_storage.h"
#include "game/init/track_loader.h"
#include "game/containers/link_membership_registry.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/sim/service_attachment.h"
#include "game/ai/avoidance/avoidable.h"
#include "game/sim/legacy/sim_model.h"
#include "game/sim/model_object.h"
#include "game/car/physics/physicsobject.h"
#include "game/car/physics/model_lifetime.h"
#include "game/car/legacy/class_008a94f8.h"
#include "game/memory/pools/fast_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL RegionLoader_Unload(void* self);
}  // namespace nfs::frontend
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep23 {
void NFS_THISCALL BuildTransform_667ff0(void* self, void* out);
}  // namespace nfs::sweep23
namespace nfs::world {
}  // namespace nfs::world



// Bodies of zPhysics.obj that have no file of their own yet.

namespace nfs::car {
// 0x00667340, 30 bytes. The track loader (0x008F834C) and the region
// loader (0x008F8334) are unloaded (0x006617E0, 0x00664250), then the
// front end is loaded on the flow manager 0x00925E70 by a tail jump to
// 0x006645C0. Track unload ignores ECX; the remaining calls are thiscall
// with no words. The caller 0x006242AF
// does not read eax. cdecl, `ret`.
using Unload667340Fn = void NFS_THISCALL(void* self);

void Unload_667340() {
    ::nfs::init::TrackLoader::Unload();
    ::nfs::Named<Unload667340Fn>(&::nfs::frontend::RegionLoader_Unload)(&::nfs::init::CurrentRegionLoader());
    ::nfs::CodeAt<Unload667340Fn>(0x006645c0u)(reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
}

}  // namespace nfs::car

namespace nfs::car {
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

// 0x00669020, 47 bytes. When slot +0x20 answers 0 and the float at +0xB4
// is strictly greater than the one at 0x00890968 (`test ah,0x41; jne`
// sends "not greater" and unordered to the fallback), the float at +0xB8;
// otherwise the float at 0x00890968. thiscall, bare `ret`.
using Value669020QueryFn = unsigned char NFS_THISCALL(void* self);

float NFS_THISCALL Value_669020(void* self) {
    if (Slot<Value669020QueryFn>(self, 0x20)(self) == 0 &&
        At<float>(self, 0xb4) > NFS_OBJ(sharedFloatZero)) {
        return At<float>(self, 0xb8);
    }
    return NFS_OBJ(sharedFloatZero);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00669050, 41 bytes. Stores a new flag byte at +0xB1 when it differs;
// a raised flag is followed by a tail call of slot +0x94 with 0 (the
// argument word is overwritten at 0x00669068 and the jump reuses it, so
// the slot is thiscall with one word). thiscall, `ret 0x4`.
using SetFlag669050SlotFn = void NFS_THISCALL(void* self, int value);

void NFS_THISCALL SetFlag_669050(void* self, unsigned char flag) {
    if (flag == At<unsigned char>(self, 0xb1)) {
        return;
    }
    At<unsigned char>(self, 0xb1) = flag;
    if (flag != 0) {
        Slot<SetFlag669050SlotFn>(self, 0x94)(self, 0);
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00669790, 40 bytes. Calls slot +0x1C of the interface at +0x2C, then
// deletes the object at +0xA8 through its slot 0 with flag 1 and clears
// the field. thiscall, bare `ret`.
using Release669790PlainFn = void NFS_THISCALL(void* self);
using Release669790DeleteFn = void NFS_THISCALL(void* self, int flags);

void NFS_THISCALL Release_669790(void* self) {
    void* const port = &At<unsigned char>(self, 0x2c);
    Slot<Release669790PlainFn>(port, 0x1c)(port);
    auto* const physicsObject = static_cast<::nfs::car::PhysicsObject*>(self);
    ::nfs::sim::SimAttachments* const owned = physicsObject->field_a8;
    if (owned != nullptr) {
        Slot<Release669790DeleteFn>(owned, 0x0)(owned, 1);
        physicsObject->field_a8 = nullptr;
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066A070, 50 bytes. Answers 1 only when there is an object at +0x114,
// bit 0 of +0x30 in what slot +0x48 of the interface at +0x2C returns is
// set, and slot +0x34 of the +0x114 object answers nonzero. thiscall,
// bare `ret`, byte answer.
using Can66a070InfoFn = void* NFS_THISCALL(void* self);
using Can66a070QueryFn = unsigned char NFS_THISCALL(void* self);

bool NFS_THISCALL CanUse_66a070(void* self) {
    if (At<void*>(self, 0x114) == nullptr) {
        return false;
    }
    void* const port = &At<unsigned char>(self, 0x2c);
    void* const info = Slot<Can66a070InfoFn>(port, 0x48)(port);
    if ((At<unsigned char>(info, 0x30) & 1) == 0) {
        return false;
    }
    void* const other = At<void*>(self, 0x114);
    return Slot<Can66a070QueryFn>(other, 0x34)(other) != 0;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066A4B0, 96 bytes. Rebinds the attribute handle at +0x9C to the
// record's collection (+0x4 of the argument, 0x0045A760) while the value
// at +0xB0 is at or below 0.0 (mask 0x41 with `jp` at 0x0066A4C4: greater
// and unordered go the other way), and in both cases -- on the other path
// only when the record's collection is already the one at +0xA0 -- copies
// the word +0xF4 of the record's +0x8 into +0xB0. Thiscall, `ret 0x4`.
using Rebind66a4b0SetFn = void NFS_THISCALL(void* self, void* collection);

void NFS_THISCALL Rebind_66a4b0(void* self, void** record) {
    if (At<float>(self, 0xb0) <= 0.0f) {
        ::nfs::CodeAt<Rebind66a4b0SetFn>(0x0045a760u)(
            static_cast<unsigned char*>(self) + 0x9c, record[1]);
        At<unsigned>(self, 0xb0) = At<unsigned>(record[2], 0xf4);
        return;
    }
    if (record[1] == At<void*>(self, 0xa0)) {
        At<unsigned>(self, 0xb0) = At<unsigned>(record[2], 0xf4);
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066A510, 43 bytes. Hashes the name at +0x1C of the record at +0x8 of
// the argument (the empty string at 0x00890978 when there is none) with
// bStringHash (0x00460BF0, cdecl) and looks it up through 0x007398D0
// (thiscall, `ret 0x4`, word answer) on the table at 0x009B26A8.
// cdecl, bare `ret`.
using Lookup66a510HashFn = unsigned(const char* text);

int Lookup_66a510(void* object) {
    void* const record = At<void*>(object, 0x8);
    const char* name = At<const char*>(record, 0x1c);
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    const unsigned hash = ::nfs::Named<Lookup66a510HashFn>(&::nfs::str::Hash)(name);
    return ::nfs::car::CarRenderRecordCatalog::FindIndex(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), hash);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066A5F0, 32 bytes. A change of the byte at +0x2D is stored and
// announced through slot +0x20 when it became non-zero, slot +0x24 when it
// became zero (both thiscall, no words). thiscall, `ret 0x4`.
using Toggle66a5f0SlotFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Toggle_66a5f0(void* self, unsigned char state) {
    if (At<unsigned char>(self, 0x2d) == state) {
        return;
    }
    At<unsigned char>(self, 0x2d) = state;
    if (state != 0) {
        Slot<Toggle66a5f0SlotFn>(self, 0x20)(self);
        return;
    }
    Slot<Toggle66a5f0SlotFn>(self, 0x24)(self);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066AFE0, 32 bytes. The enclosing object at -0x34 is asked through its
// slot +0x20 (thiscall, one word: the argument, answers in al); on yes this
// object's slot +0x60 runs (thiscall, no words). thiscall, `ret 0x4`.
using Check66afe0AskFn = bool NFS_THISCALL(void* self, unsigned value);
using Check66afe0RunFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Check_66afe0(void* self, unsigned value) {
    void* const outer = static_cast<unsigned char*>(self) - 0x34;
    if (Slot<Check66afe0AskFn>(outer, 0x20)(outer, value)) {
        Slot<Check66afe0RunFn>(self, 0x60)(self);
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066B080, 76 bytes. Hands the tuning word [[+0xAC]+0x8] to 0x006E9F20
// (thiscall, `ret 0x4`), then caches attribute 0xC141F7F8 of the instance
// at +0xA4 into +0xD4 (GetAttributePointer 0x00454810, thiscall,
// `ret 0x8`; DefaultDataArea 0x006269B0, cdecl, when it is absent).
// thiscall with no stack words, `ret`.
using Refresh66b080DefaultFn = void*(unsigned size);

void NFS_THISCALL Refresh_66b080(void* self) {
    auto* const obj = static_cast<::nfs::sim::Sim_Model*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    ::nfs::sim::ModelObject::EnsureServiceHandle(
        static_cast<::nfs::sim::ModelObject*>(self),
        reinterpret_cast<void*>(At<unsigned>(obj->field_ac, 0x8)));
    const unsigned* const found = static_cast<const unsigned*>(
        ::nfs::attrib::GetValuePtr(at + 0xa4, 0xc141f7f8u,
                                                       0));
    if (found != nullptr) {
        At<unsigned>(self, 0xd4) = *found;
        return;
    }
    At<unsigned>(self, 0xd4) = *static_cast<const unsigned*>(
        ::nfs::Named<Refresh66b080DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4));
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066B0D0, 46 bytes. Clears +0xD4; when bit 0 of the byte at +0xDA is
// set, drops the link at +0x94 through 0x00480F90 (cdecl, one word) and
// clears the bit. thiscall, bare `ret`.

void NFS_THISCALL Unlink_66b0d0(void* self) {
    const unsigned char flags = At<unsigned char>(self, 0xda);
    At<int>(self, 0xd4) = 0;
    if ((flags & 1) == 0) {
        return;
    }
    ::nfs::containers::LinkMembershipRegistry::RemoveFirst(&At<unsigned char>(self, 0x94));
    At<unsigned char>(self, 0xda) &= 0xfe;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066B100, 65 bytes. Fills a 4x4 matrix: when the vtable slot +0x20
// (thiscall, no stack words; asked twice) answers an object, that object's
// slot +0x64 (thiscall, one word) is tail called with the output; else
// with a body at +0x9C, 0x00667FF0 (thiscall on it, `ret 0x4`) is tail
// called; else the sixteen words at 0x008A3028 are copied out (`rep
// movsd`). Thiscall, `ret 0x4` (vtables 0x008A9950 and 0x008A9CB8 slot
// 15).
using Matrix66b100Fn = void* NFS_THISCALL(void* self);
using Matrix66b100FillFn = void NFS_THISCALL(void* self, void* out);

void NFS_THISCALL GetMatrix_66b100(void* self, void* out) {
    if (Slot<Matrix66b100Fn>(self, 0x20)(self) != nullptr) {
        void* const inner = Slot<Matrix66b100Fn>(self, 0x20)(self);
        Slot<Matrix66b100FillFn>(inner, 0x64)(inner, out);
        return;
    }
    // self is the subobject at +0x34: table 0x008A9950 (0x008A9CB8,
    // 0x008A9DD8 in the derived models), laid there by 0x006722C0.
    auto* const model = reinterpret_cast<::nfs::sim::Sim_Model*>(
        static_cast<unsigned char*>(self) - 0x34);
    void* const body = model->field_d0;
    if (body != nullptr) {
        ::nfs::Named<Matrix66b100FillFn>(&::nfs::sweep23::BuildTransform_667ff0)(body, out);
        return;
    }
    ::nfs::CopyWords(out, ::nfs::math::IdentityTransform(),
                     0x10u);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066B3B0, 77 bytes. Slot 51 of vtable 0x008A9CB8 (this is the
// subobject at +0xB0 of the part, +0xE4 of the whole): the part's slots
// +0x64 and +0x7C, then 0x006EEC20, 0x006E9F80 and 0x006E9F60 (thiscall)
// on the whole; the flag word +0x10 behind the handle [+0xD0] of the
// whole loses bit 8 when the handle is set. thiscall, `ret`.
using Shut66b3b0Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Shut_66b3b0(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    void* const part = at - 0xb0;
    Slot<Shut66b3b0Fn>(part, 0x64)(part);
    Slot<Shut66b3b0Fn>(part, 0x7c)(part);
    void* const whole = at - 0xe4;
    static_cast<::nfs::sim::SimulationServiceAttachment*>(whole)->ReleaseCurrent();
    ::nfs::sim::ModelObject::ReleaseHeldSound(
        static_cast<::nfs::sim::ModelObject*>(whole));
    CodeAt<Shut66b3b0Fn>(0x006e9f60u)(whole);
    void** const handle = At<void**>(whole, 0xd0);
    if (handle != nullptr) {
        At<unsigned>(*handle, 0x10) &= 0xfffffeffu;
    }
}

}  // namespace nfs::car

namespace nfs::car {
void Class_008A94F8::Initialize(void* vehicle) {
    // The constructor reads the previous owner before publishing the new one.
    auto* const previous = static_cast<unsigned char*>(owner);
    base.Initialize(previous != nullptr ? previous + 0x34 : nullptr);
    base.vtable = NFS_AT(smackablePhysicsBaseTable);
    owner = vehicle;
    base.owner = vehicle != nullptr
        ? static_cast<unsigned char*>(vehicle) + 0x94 : nullptr;
}

Class_008A94F8* NFS_THISCALL Construct_66b400(Class_008A94F8* self, void* owner) {
    self->Initialize(owner);
    return self;
}

Class_008A94F8* Class_008A94F8::DeleteIncoming(
    Class_008A94F8* self, const volatile unsigned char* flags) {
    self->base.Destroy();
    if ((*flags & 1u) != 0u && Opaque(self) != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(Class_008A94F8), nullptr);
    }
    return self;
}

Class_008A94F8* NFS_THISCALL Class_008A94F8::DeleteEntry(Class_008A94F8*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteIncoming) : "memory");
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066B630, 50 bytes. On the object 0x34 bytes below runs 0x006EEC20
// and 0x006E9F80 (both thiscall, bare `ret`), then this slot +0x7C, and
// clears bit 0x100 of the flags at +0x10 of the trigger behind the holder
// at +0xD0 of the lower object, when there is one. thiscall, bare `ret`.
using Stop66b630Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Stop_66b630(void* self) {
    void* const object = static_cast<unsigned char*>(self) - 0x34;
    static_cast<::nfs::sim::SimulationServiceAttachment*>(object)->ReleaseCurrent();
    ::nfs::sim::ModelObject::ReleaseHeldSound(
        static_cast<::nfs::sim::ModelObject*>(object));
    Slot<Stop66b630Fn>(self, 0x7c)(self);
    void** const holder = At<void**>(object, 0xd0);
    if (holder != nullptr) {
        At<unsigned>(*holder, 0x10) &= 0xfffffeffu;
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066B6E0, 75 bytes. Looks up the word +0x2C (0x00723C90, cdecl), the
// pack of its first short (0x00723D80, cdecl), the 64-byte entry of its
// second short in the pack's table +0x20, and the 72-byte item named by
// the entry's short +0x3E in the pack's table +0x18; answers the item's
// word +0x44, or 0 where any step comes back null (the sums included).
// thiscall with no stack words, `ret`.
using Find66b6e0RecordFn = const short*(unsigned key);
using Find66b6e0PackFn = void*(int index);

unsigned NFS_THISCALL Find_66b6e0(void* self) {
    const short* const record =
        ::nfs::CodeAt<Find66b6e0RecordFn>(0x00723c90u)(At<unsigned>(self, 0x2c));
    if (record == nullptr) {
        return 0;
    }
    void* const pack = ::nfs::CodeAt<Find66b6e0PackFn>(0x00723d80u)(record[0]);
    if (pack == nullptr) {
        return 0;
    }
    const unsigned entry = static_cast<unsigned>(record[1] * 64) +
                           At<unsigned>(pack, 0x20);
    if (entry == 0) {
        return 0;
    }
    const short index = At<short>(reinterpret_cast<void*>(entry), 0x3e);
    const unsigned item =
        static_cast<unsigned>(index * 72) + At<unsigned>(pack, 0x18);
    if (item == 0) {
        return 0;
    }
    return At<unsigned>(reinterpret_cast<void*>(item), 0x44);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

}  // namespace

namespace {

// 0x00723C90 -- cdecl, one word: the placement for a key.
using Find66b730Fn = const short*(unsigned key);
// 0x00723D80 -- cdecl, one word: the section for an index.
using Section66b730Fn = void*(int index);

}  // namespace

// 0x0066B730, 113 bytes. First non-zero of four words in a placement's
// table entry: placement for [+0x2C], its section, the 64-byte record by
// the second short, the 72-byte entry by that record's short at +0x3E.
// Any missing link, or four zero words, gives 0x0C7395A8. thiscall,
// `ret 0x4`; the word goes through the hidden pointer, which is answered.
unsigned* NFS_THISCALL Lookup_66b730(void* self, unsigned* out) {
    const short* const placement =
        ::nfs::CodeAt<Find66b730Fn>(0x00723c90u)(At<unsigned>(self, 0x2C));
    if (placement != nullptr) {
        void* const section =
            ::nfs::CodeAt<Section66b730Fn>(0x00723d80u)(placement[0]);
        if (section != nullptr) {
            const unsigned record =
                (static_cast<unsigned>(placement[1]) << 6) +
                At<unsigned>(section, 0x20);
            if (record != 0u) {
                const int slot =
                    *reinterpret_cast<const short*>(record + 0x3Eu);
                const unsigned entry =
                    At<unsigned>(section, 0x18) +
                    static_cast<unsigned>(slot * 9) * 8u;
                if (entry != 0u) {
                    const unsigned* const words =
                        reinterpret_cast<const unsigned*>(entry + 0x18u);
                    for (int i = 0; i < 4; ++i) {
                        if (words[i] != 0u) {
                            *out = words[i];
                            return out;
                        }
                    }
                }
            }
        }
    }
    *out = 0x0C7395A8u;
    return out;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00667340, nfs::car::Unload_667340);
NFS_DIAGNOSTIC_CODE(0x00667340, nfs::car::Unload_667340);
NFS_BIND_CODE(0x00669020, nfs::car::Value_669020);
NFS_DIAGNOSTIC_CODE(0x00669020, nfs::car::Value_669020);
NFS_BIND_CODE(0x00669050, nfs::car::SetFlag_669050);
NFS_DIAGNOSTIC_CODE(0x00669050, nfs::car::SetFlag_669050);
NFS_BIND_CODE(0x00669790, nfs::car::Release_669790);
NFS_DIAGNOSTIC_CODE(0x00669790, nfs::car::Release_669790);
NFS_BIND_CODE(0x0066a070, nfs::car::CanUse_66a070);
NFS_DIAGNOSTIC_CODE(0x0066a070, nfs::car::CanUse_66a070);
NFS_BIND_CODE(0x0066a4b0, nfs::car::Rebind_66a4b0);
NFS_DIAGNOSTIC_CODE(0x0066a4b0, nfs::car::Rebind_66a4b0);
NFS_BIND_CODE(0x0066a510, nfs::car::Lookup_66a510);
NFS_DIAGNOSTIC_CODE(0x0066a510, nfs::car::Lookup_66a510);
NFS_BIND_CODE(0x0066a5f0, nfs::car::Toggle_66a5f0);
NFS_DIAGNOSTIC_CODE(0x0066a5f0, nfs::car::Toggle_66a5f0);
NFS_BIND_CODE(0x0066afe0, nfs::car::Check_66afe0);
NFS_DIAGNOSTIC_CODE(0x0066afe0, nfs::car::Check_66afe0);
NFS_BIND_CODE(0x0066b080, nfs::car::Refresh_66b080);
NFS_DIAGNOSTIC_CODE(0x0066b080, nfs::car::Refresh_66b080);
NFS_BIND_CODE(0x0066b0d0, nfs::car::Unlink_66b0d0);
NFS_DIAGNOSTIC_CODE(0x0066b0d0, nfs::car::Unlink_66b0d0);
NFS_BIND_CODE(0x0066b100, nfs::car::GetMatrix_66b100);
NFS_DIAGNOSTIC_CODE(0x0066b100, nfs::car::GetMatrix_66b100);
NFS_BIND_CODE(0x0066b3b0, nfs::car::Shut_66b3b0);
NFS_DIAGNOSTIC_CODE(0x0066b3b0, nfs::car::Shut_66b3b0);
NFS_BIND_CODE(0x0066b400, nfs::car::Construct_66b400);
NFS_DIAGNOSTIC_CODE(0x0066b400, nfs::car::Construct_66b400);
NFS_BIND_CODE(0x006729f0, nfs::car::Class_008A94F8::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006729f0, nfs::car::Class_008A94F8::DeleteEntry);
NFS_BIND_CODE(0x0066b630, nfs::car::Stop_66b630);
NFS_DIAGNOSTIC_CODE(0x0066b630, nfs::car::Stop_66b630);
NFS_BIND_CODE(0x0066b6e0, nfs::car::Find_66b6e0);
NFS_DIAGNOSTIC_CODE(0x0066b6e0, nfs::car::Find_66b6e0);
NFS_BIND_CODE(0x0066b730, nfs::car::Lookup_66b730);
NFS_DIAGNOSTIC_CODE(0x0066b730, nfs::car::Lookup_66b730);

namespace nfs::car {

void NFS_THISCALL GetVehicleMatrixFromInterface(void* face, void* output) {
    GetMatrix_66b100(static_cast<char*>(face) - 0x60, output);
}

attrib::CollectionHandle* NFS_THISCALL PhysicsModel::AttributesEntry(IModel*) {
    constexpr unsigned offset = offsetof(PhysicsModel, attributes) - offsetof(sim::ModelObject, modelInterface);
    static_assert(offset == 0x70);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" :: "i"(offset) : "eax");
}

attrib::CollectionHandle* NFS_THISCALL
PhysicsModel::AttributesFromMembershipEntry(sim::RegisteredInterface*) {
    constexpr unsigned adjustment = offsetof(PhysicsModel, membership) - offsetof(sim::ModelObject, modelInterface);
    static_assert(adjustment == 0x60);
    asm volatile("sub $%c0,%%ecx\n\tjmp %P1" :: "i"(adjustment), "i"(&PhysicsModel::AttributesEntry));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00672740, nfs::car::GetVehicleMatrixFromInterface);
NFS_DIAGNOSTIC_CODE(0x00672740, nfs::car::GetVehicleMatrixFromInterface);

NFS_BIND_CODE(0x006726d0, nfs::car::PhysicsModel::AttributesFromMembershipEntry);
NFS_DIAGNOSTIC_CODE(0x006726d0, nfs::car::PhysicsModel::AttributesFromMembershipEntry);
NFS_BIND_CODE(0x00672690, nfs::car::PhysicsModel::AttributesEntry);
NFS_DIAGNOSTIC_CODE(0x00672690, nfs::car::PhysicsModel::AttributesEntry);
