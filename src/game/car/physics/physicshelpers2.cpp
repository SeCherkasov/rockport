#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/registered_interface.h"
#include "game/sim/legacy/sim_model.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/car/vehicles/physics_vehicle_registry.h"
#include "core/original.h"
#include "game/car/legacy/class_008a96cc.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL PublishRatio_66a200(void* self);
}  // namespace nfs::attrib
namespace nfs::car {
void* RecordAt_723c90(unsigned index);
}  // namespace nfs::car
namespace nfs::message {
unsigned* RBSimpleParams_TypeName(unsigned* out);
}  // namespace nfs::message
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl
namespace nfs::sweep01 {
}  // namespace nfs::sweep01



// Advance, Bind, Construct, Fetch and others, zPhysics.obj.

namespace nfs::car {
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

// 0x0066B7D0, 32 bytes. The record of the index at +0x2C (0x00723C90,
// cdecl, one word); without one the answer is zero, with one it is 1 when
// bit 4 of its byte at +0x4 is clear (`shr 4; not; and 1`). thiscall with
// no stack words, `ret`.
using Flag66b7d0RecordFn = void*(unsigned index);

unsigned NFS_THISCALL Flag_66b7d0(void* self) {
    unsigned char* const record = static_cast<unsigned char*>(
        ::nfs::Named<Flag66b7d0RecordFn>(&::nfs::car::RecordAt_723c90)(At<unsigned>(self, 0x2c)));
    if (record == nullptr) {
        return 0u;
    }
    return ~(static_cast<unsigned>(record[4]) >> 4) & 0x1u;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0066C940, 88 bytes. Three ramps (UMath::Ramp 0x00401AE0, cdecl,
// value/low/high words, answer in st(0)) of +0x8, +0x0 and +0x4 against
// the global pairs 0x0092C580/0x009261A4, 0x0092C578/0x0092619C and
// 0x0092C57C/0x009261A0, stored rounded to +0x10, +0x14 (as one
// [0x0089096C] minus the ramp, `fsubr` at 0x0066C971) and +0xC.
// thiscall with no stack words, `ret`.
using Ramps66c940RampFn = float(unsigned value, unsigned low,
                                      unsigned high);

void NFS_THISCALL Ramps_66c940(void* self) {
    At<float>(self, 0x10) = static_cast<float>(
        ::nfs::CodeAt<Ramps66c940RampFn>(0x00401ae0u)(
            At<unsigned>(self, 0x8), Global<unsigned>(NFS_AT(bss_0092C580)),
            Global<unsigned>(NFS_AT(bss_009261A4))));
    const long double second = ::nfs::CodeAt<Ramps66c940RampFn>(0x00401ae0u)(
        At<unsigned>(self, 0x0), Global<unsigned>(NFS_AT(bss_0092C578)),
        Global<unsigned>(NFS_AT(bss_0092619C)));
    At<float>(self, 0x14) =
        static_cast<float>(NFS_OBJ(sharedUnitAndBaseInterface, .unity) - second);
    At<float>(self, 0xc) = static_cast<float>(
        ::nfs::CodeAt<Ramps66c940RampFn>(0x00401ae0u)(
            At<unsigned>(self, 0x4), Global<unsigned>(NFS_AT(bss_0092C57C)),
            Global<unsigned>(NFS_AT(bss_009261A0))));
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066ECF0, 65 bytes. Reads a 16-byte value: with a cached pointer at
// +0xC only key 0 is served, from that pointer; without one the cursor
// (Attrib_CursorGetValuePtr 0x00454C30, thiscall, `ret 0x4`) is asked for
// the key. A found value is copied out word +0xC first, then +0x0, +0x4,
// +0x8. Answers whether it was. Thiscall, `ret 0x8`.

bool NFS_THISCALL Read_66ecf0(void* self, unsigned key, unsigned* out) {
    unsigned* value = At<unsigned*>(self, 0xc);
    if (value != nullptr) {
        if (key != 0u) {
            return false;
        }
    } else {
        value = static_cast<unsigned*>(::nfs::attrib::CursorGetValuePtr(
            reinterpret_cast<::nfs::attrib::EntryCursor*>(self), static_cast<int>(key)));
    }
    if (value == nullptr) {
        return false;
    }
    out[3] = value[3];
    out[0] = value[0];
    out[1] = value[1];
    out[2] = value[2];
    return true;
}

}  // namespace nfs::car

namespace nfs::car {// 0x0066EF70, 53 bytes. Reads a two-word attribute value: from the cached
// value pointer +0xC when there is one and the index is 0 (any other index
// answers false), else from the cursor lookup 0x00454C30 (thiscall,
// `ret 0x4`) with the index; a null source answers false. thiscall,
// `ret 0x8`.

bool NFS_THISCALL ReadPair_66ef70(void* self, int index, unsigned* out) {
    unsigned* source = At<unsigned*>(self, 0xc);
    if (source != nullptr) {
        if (index != 0) {
            return false;
        }
    } else {
        source = static_cast<unsigned*>(::nfs::attrib::CursorGetValuePtr(
            reinterpret_cast<::nfs::attrib::EntryCursor*>(self), index));
    }
    if (source == nullptr) {
        return false;
    }
    out[0] = source[0];
    out[1] = source[1];
    return true;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066EFB0, 53 bytes. The same lookup, writing the two words of the
// argument into the value instead. thiscall, `ret 0x8`.
bool NFS_THISCALL WritePair_66efb0(void* self, int index,
                                   const unsigned* in) {
    unsigned* target = At<unsigned*>(self, 0xc);
    if (target != nullptr) {
        if (index != 0) {
            return false;
        }
    } else {
        target = static_cast<unsigned*>(::nfs::attrib::CursorGetValuePtr(
            reinterpret_cast<::nfs::attrib::EntryCursor*>(self), index));
    }
    if (target == nullptr) {
        return false;
    }
    target[0] = in[0];
    target[1] = in[1];
    return true;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066EFF0, 59 bytes. Reads a three-word value: from the cached pointer
// +0xC when it is set (only for key 0; other keys answer false), else from
// the cursor (Attrib_CursorGetValuePtr 0x00454C30, thiscall, `ret 0x4`),
// false when that is null. thiscall, `ret 0x8`.

bool NFS_THISCALL ReadValue_66eff0(void* self, unsigned key,
                                   unsigned* out) {
    const unsigned* source = At<const unsigned*>(self, 0xc);
    if (source != nullptr) {
        if (key != 0) {
            return false;
        }
    } else {
        source = static_cast<const unsigned*>(::nfs::attrib::CursorGetValuePtr(
            reinterpret_cast<::nfs::attrib::EntryCursor*>(self), static_cast<int>(key)));
        if (source == nullptr) {
            return false;
        }
    }
    out[0] = source[0];
    out[1] = source[1];
    out[2] = source[2];
    return true;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066F090, 49 bytes. Binds a reference (the second argument) to a
// value: without a fixed value at +0xC the value comes from
// Attrib_CursorGetValuePtr (0x00454C30, thiscall on this, `ret 0x4`) for
// the first argument; with one, only a zero first argument may use it and
// any other answers 0. A found value is assigned through
// Attrib::RefSpec::operator= (0x0045BEB0, thiscall, `ret 0x4`) and the
// answer is 1. thiscall, `ret 0x8`.

bool NFS_THISCALL Bind_66f090(void* self, int key, void* reference) {
    void* value = At<void*>(self, 0xc);
    if (value != nullptr) {
        if (key != 0) {
            return false;
        }
    } else {
        value = ::nfs::attrib::CursorGetValuePtr(
            reinterpret_cast<::nfs::attrib::EntryCursor*>(self), key);
    }
    if (value == nullptr) {
        return false;
    }
    static_cast<::nfs::attrib::CollectionRef*>(reference)->AssignFrom(
        static_cast<const ::nfs::attrib::CollectionRef*>(value));
    return true;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

}  // namespace

// 0x0066F410, 51 bytes. The mirror of 0x0066F090: the value is found the
// same way (the fixed one at +0xC only for a zero key, else
// Attrib_CursorGetValuePtr on this), but here the found value is the
// target and the second argument the source of RefSpec::operator=.
// Answers 1 when a value was found. thiscall, `ret 0x8`.
bool NFS_THISCALL Fetch_66f410(void* self, int key, const void* source) {
    void* value = At<void*>(self, 0xc);
    if (value != nullptr) {
        if (key != 0) {
            return false;
        }
    } else {
        value = ::nfs::attrib::CursorGetValuePtr(
            reinterpret_cast<::nfs::attrib::EntryCursor*>(self), key);
    }
    if (value == nullptr) {
        return false;
    }
    static_cast<::nfs::attrib::CollectionRef*>(value)->AssignFrom(
        static_cast<const ::nfs::attrib::CollectionRef*>(source));
    return true;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066FC40, 45 bytes. Constructor: base vtable 0x00890970, the argument
// kept at +0x4 and also used as the list the object joins through
// 0x005D7930 (_IList::Add, thiscall, list in ecx loaded at 0x0066FC43)
// under the key 0x00668430; bumps the counter at 0x0092C670 and installs
// the class vtable 0x008A96CC. thiscall, `ret 0x4`, answers this.
using Construct66fc40AddFn = void* NFS_THISCALL(void* list, unsigned key,
                                                const void* value);

void* NFS_THISCALL Construct_66fc40(void* self, void* list) {
    auto* const obj = static_cast<::nfs::car::Class_008A96CC*>(self);
    obj->field_0 = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    obj->field_4 = list;
    ::nfs::Named<Construct66fc40AddFn>(&::nfs::stl::SortedInsert8)(list,
        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::PlaceableScenery>(),
                                              self);
    ++Global<int>(NFS_AT(bss_0092C670));
    obj->field_0 = NFS_AT(rdata_008A9504, 0x1c8);
    return self;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0066FD50, 70 bytes. Params constructor: the type name hash goes to
// +0x0 (RBSimpleParams::TypeName 0x006686D0, cdecl, one word), +0x4 gets
// 0xA6B47FAC, +0x8 the object itself and +0x10..+0x24 the six words.
// thiscall, `ret 0x18`, answers this.
using Params66fd50NameFn = unsigned*(unsigned* out);

void* NFS_THISCALL Construct_66fd50(void* self, unsigned first,
                                    unsigned second, unsigned third,
                                    unsigned fourth, unsigned fifth,
                                    unsigned sixth) {
    ::nfs::Named<Params66fd50NameFn>(&::nfs::message::RBSimpleParams_TypeName)(
        static_cast<unsigned*>(self));
    At<unsigned>(self, 0x4) = 0xa6b47facu;
    At<unsigned>(self, 0x10) = first;
    At<unsigned>(self, 0x14) = second;
    At<unsigned>(self, 0x18) = third;
    At<unsigned>(self, 0x1c) = fourth;
    At<void*>(self, 0x8) = self;
    At<unsigned>(self, 0x20) = fifth;
    At<unsigned>(self, 0x24) = sixth;
    return self;
}

}  // namespace nfs::car


namespace nfs::car {
// 0x006701A0, 76 bytes. Walks the intrusive list headed at 0x0092C510
// (link at +0xC8 of each object, the head itself the end sentinel) and
// deletes (slot +0x0 with 1, thiscall) every object whose byte +0x48 is
// set; the next link is read before the call. Cdecl, `ret`.
using Purge6701a0DeleteFn = void* NFS_THISCALL(void* self, unsigned flags);

void Purge_6701a0() {
    auto* const head = &PhysicsVehicleRegistry();
    void* link = head->next;
    while (link != head) {
        auto* const current = PhysicsVehicleFromRegistryLink(link);
        // Capture next before the deleting callback can unlink this vehicle.
        void* const next = current->physicsRegistryLink.next;
        if (current->field_48 != 0) {
            Slot<Purge6701a0DeleteFn>(current, 0x0)(current, 1);
        }
        link = next;
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00670B60, 35 bytes. The step goes to 0x00670A30 and 0x0066A170 (both
// thiscall, `ret 0x4`), then 0x0066A200 (thiscall, `ret`). The original
// copies the step word with `mov`, so it is handed on as its bits, never
// through the x87 stack. thiscall, `ret 0x4`.
using Step670b60PendingFn = void NFS_THISCALL(void* self, unsigned step);
using Step670b60AccumulateFn = void NFS_THISCALL(void* self, unsigned step);
using Step670b60PublishFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Step_670b60(void* self, float step) {
    const unsigned bits = __builtin_bit_cast(unsigned, step);
    ::nfs::CodeAt<Step670b60PendingFn>(0x00670a30u)(self, bits);
    ::nfs::CodeAt<Step670b60AccumulateFn>(0x0066a170u)(self, bits);
    ::nfs::Named<Step670b60PublishFn>(&::nfs::attrib::PublishRatio_66a200)(self);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00672630, 81 bytes. Slot 26 of vtable 0x008A98D0 and kin (this is
// the subobject at +0x60): the three halfwords at +0x10 of the record
// slot +0x40 of this - 0x60 hands out, each times [0x00890D60], rounded
// into out. thiscall, `ret 0x4`.
using Unpack672630GetFn = unsigned char* NFS_THISCALL(void* self);

void NFS_THISCALL Unpack_672630(void* self, float* out) {
    void* const outer = static_cast<unsigned char*>(self) - 0x60;
    const short* const packed = reinterpret_cast<const short*>(
        Slot<Unpack672630GetFn>(outer, 0x40)(outer) + 0x10);
    const long double scale = NFS_OBJ(earlySharedFloat0p001);
    out[0] = static_cast<float>(static_cast<long double>(packed[0]) * scale);
    out[1] = static_cast<float>(static_cast<long double>(packed[1]) * scale);
    out[2] = static_cast<float>(static_cast<long double>(packed[2]) * scale);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066b7d0, nfs::car::Flag_66b7d0);
NFS_DIAGNOSTIC_CODE(0x0066b7d0, nfs::car::Flag_66b7d0);
NFS_BIND_CODE(0x0066c940, nfs::car::Ramps_66c940);
NFS_DIAGNOSTIC_CODE(0x0066c940, nfs::car::Ramps_66c940);
NFS_BIND_CODE(0x0066ecf0, nfs::car::Read_66ecf0);
NFS_DIAGNOSTIC_CODE(0x0066ecf0, nfs::car::Read_66ecf0);
NFS_BIND_CODE(0x0066ef70, nfs::car::ReadPair_66ef70);
NFS_DIAGNOSTIC_CODE(0x0066ef70, nfs::car::ReadPair_66ef70);
NFS_BIND_CODE(0x0066efb0, nfs::car::WritePair_66efb0);
NFS_DIAGNOSTIC_CODE(0x0066efb0, nfs::car::WritePair_66efb0);
NFS_BIND_CODE(0x0066eff0, nfs::car::ReadValue_66eff0);
NFS_DIAGNOSTIC_CODE(0x0066eff0, nfs::car::ReadValue_66eff0);
NFS_BIND_CODE(0x0066f090, nfs::car::Bind_66f090);
NFS_DIAGNOSTIC_CODE(0x0066f090, nfs::car::Bind_66f090);
NFS_BIND_CODE(0x0066f410, nfs::car::Fetch_66f410);
NFS_DIAGNOSTIC_CODE(0x0066f410, nfs::car::Fetch_66f410);
NFS_BIND_CODE(0x0066fc40, nfs::car::Construct_66fc40);
NFS_DIAGNOSTIC_CODE(0x0066fc40, nfs::car::Construct_66fc40);
NFS_BIND_CODE(0x0066fd50, nfs::car::Construct_66fd50);
NFS_DIAGNOSTIC_CODE(0x0066fd50, nfs::car::Construct_66fd50);
NFS_BIND_CODE(0x006701a0, nfs::car::Purge_6701a0);
NFS_DIAGNOSTIC_CODE(0x006701a0, nfs::car::Purge_6701a0);
NFS_BIND_CODE(0x00670b60, nfs::car::Step_670b60);
NFS_DIAGNOSTIC_CODE(0x00670b60, nfs::car::Step_670b60);
NFS_BIND_CODE(0x00672630, nfs::car::Unpack_672630);
NFS_DIAGNOSTIC_CODE(0x00672630, nfs::car::Unpack_672630);
