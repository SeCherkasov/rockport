#include "game/car/parts/draw_vehicle_interface_tables.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/transforms/identity_transform.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/effects/soundcar.h"
#include "game/car/physics/world_contact_solver.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl
namespace nfs::sweep23 {
}  // namespace nfs::sweep23



// Append, Construct, Entry, Forward and others, zPhysicsBehaviors.obj.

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

// 0x006936F0, 55 bytes. Fills a four-by-four matrix (vtable 0x008AB250
// slot 19): from slot +0x64 of the object answered by slot +0x20 (both
// thiscall, the first a tail jump with the argument), else from the
// transform builder 0x00667FF0 (thiscall, `ret 0x4`, a tail jump) on
// +0x6C, else a copy of the sixteen words at 0x008A3028 (`rep movs`,
// eax left 0). thiscall, `ret 0x4`.
using Matrix6936f0SourceFn = void* NFS_THISCALL(void* self);
using Matrix6936f0FillFn = unsigned NFS_THISCALL(void* self, void* out);

unsigned NFS_THISCALL GetMatrix_6936f0(void* self, void* out) {
    void* const source = Slot<Matrix6936f0SourceFn>(self, 0x20)(self);
    if (source != nullptr) {
        return Slot<Matrix6936f0FillFn>(source, 0x64)(source, out);
    }
    void* const builder = At<void*>(self, 0x6c);
    if (builder != nullptr) {
        return ::nfs::CodeAt<Matrix6936f0FillFn>(0x00667ff0u)(builder, out);
    }
    ::nfs::CopyWords(out, ::nfs::math::IdentityTransform(), 16);
    return 0;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00694640, 31 bytes. 0x00694160 (thiscall, `ret 0x4`) services the
// target, then the target's +0xE8 takes this object's +0x98. thiscall,
// `ret 0x4`.
void NFS_THISCALL Service_694640(void* self, void* target) {
    // Native694642 holds this target before the base call.
    asm volatile("" : "+r"(target) :: "memory");
    SoundCar::ServiceEntry(self, target);
    At<unsigned>(target, 0xe8) = At<unsigned>(self, 0x98);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00694DD0, 31 bytes. The 32-byte entries of the ring start at +0x10;
// while the count at +0 is below the capacity at +8 (signed `jge`) the
// first entry is the answer, otherwise the one after the index at +4,
// wrapped by signed division (`cdq; idiv`). thiscall with no stack words,
// `ret`.
unsigned char* NFS_THISCALL Entry_694dd0(void* self) {
    unsigned char* const entries = static_cast<unsigned char*>(self) + 0x10;
    const int capacity = At<int>(self, 0x8);
    if (At<int>(self, 0x0) < capacity) {
        return entries;
    }
    const int index = (At<int>(self, 0x4) + 1) % capacity;
    return entries + index * 32;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00696950, 53 bytes. Constructor of a behaviour interface: the base
// table 0x00890970 and the owner list at +0x4, registration in that list
// (UTL::COM::Object::_IList::Add 0x005D7930, thiscall on the list,
// `ret 0x8`, key 0x00622540 and this), then the class tables 0x008AB360 at
// +0x0 and 0x008AB070 at +0x8 (0x008AB0A8 is stored first and replaced).
// thiscall, `ret 0x4`, answers this.
using Construct696950AddFn = void* NFS_THISCALL(void* list, unsigned key,
                                                const void* value);

void* NFS_THISCALL Construct_696950(void* self, void* list) {
    At<unsigned>(self, 0x0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    At<void*>(self, 0x4) = list;
    ::nfs::Named<Construct696950AddFn>(&::nfs::stl::SortedInsert8)(list, CodeAddress(0x00622540u),
                                              self);
    At<unsigned>(self, 0x8) = NFS_AT(rdata_008AAF88, 0x120);
    At<unsigned>(self, 0x0) = ::nfs::car::kRigidBodyArticulationTable.Address();
    At<unsigned>(self, 0x8) = NFS_AT(rdata_008AAF88, 0xe8);
    return self;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00696B40, 149 bytes. Appends a record-array view to the list at this:
// a 0x18-byte node from gFastMem (0x005D29D0, thiscall on 0x00925B30,
// `ret 0x8`) is built by 0x00696A90 (thiscall, `ret 0x14`) from the five
// stack words passed straight through -- the two early `push ecx` at
// 0x00696B84 are its fourth and fifth words, not a local -- and its
// answer is linked at the tail (prev at +0x4). +0xC grows by the third
// word, the count at +0x8 by one. A failed allocation links null, as the
// original does. Answers 1 in al. Thiscall, `ret 0x14`; FuncInfo
// 0x008DF798.
using Ctor696b40Fn = void* NFS_THISCALL(void* self, unsigned owner,
                                        unsigned records, unsigned count,
                                        unsigned extra, unsigned borrow);

unsigned char NFS_THISCALL Append_696b40(void* self, unsigned owner,
                                         unsigned records, unsigned count,
                                         unsigned extra, unsigned borrow) {
    void* node = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x18u, nullptr);
    if (node != nullptr) {
        node = ::nfs::CodeAt<Ctor696b40Fn>(0x00696a90u)(
            node, owner, records, count, extra, borrow);
    } else {
        node = nullptr;
    }
    node = ::nfs::Opaque(node);
    void* const tail = At<void*>(self, 0x4);
    At<void*>(tail, 0x0) = node;
    At<void*>(self, 0x4) = node;
    At<void*>(node, 0x4) = tail;
    At<void*>(node, 0x0) = self;
    At<unsigned>(self, 0xc) += count;
    At<unsigned>(self, 0x8) += 1u;
    return 1;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00697120, 43 bytes. Forwards to 0x00696B40 (thiscall, `ret 0x14`, byte
// answer) on the member at +0xB8 with the words reordered: the first
// argument is the fourth, then the second, the third, the first and the
// sixth; the fifth is dropped. Frame arithmetic: [esp+0x18] at entry is
// the sixth, [esp+0x14]/[esp+0x10] after two pushes the third/second,
// [esp+0x1C] after three pushes the fourth. thiscall, `ret 0x18`.
using Forward697120Fn = unsigned char NFS_THISCALL(void* self, unsigned a,
                                                   unsigned b, unsigned c,
                                                   unsigned d, unsigned e);

unsigned char NFS_THISCALL Forward_697120(void* self, unsigned first,
                                          unsigned second, unsigned third,
                                          unsigned fourth, unsigned,
                                          unsigned sixth) {
    return ::nfs::Named<Forward697120Fn>(&::nfs::car::Append_696b40)(
        &At<unsigned char>(self, 0xb8), fourth, second, third, first,
        sixth);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

namespace {

// A float stored to memory and read back, rounded as stored.
inline float Narrow699410(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// 0x006269B0 -- Attrib::DefaultDataArea, cdecl (bytes).
using ResolveDefaultFn = void*(unsigned bytes);
// 0x00487160 -- builds the 0x114-byte query from `source`, `ret 0x4`.
// 0x005C5E80 -- square root, cdecl (value), wide answer.
using ResolveRootFn = long double(float value);
using ResolveFillFn = void NFS_THISCALL(void* self, void* handle,
                                        float* probe, void* query);
using ResolveGetFn = void* NFS_THISCALL(void* self);
using ResolvePostFn = void NFS_THISCALL(void* self, float* record,
                                        int flag);

// 0x00699410, 1187 bytes. RigidBody::ResolveWorldCollision: the sibling
// of 0x00697CE0 for one probe. thiscall, six stack words (from, to, the
// contact record or null, a tag, the collection handle, an offset),
// `ret 0x18`; answers the contact normal's length, or 0 without a hit.
// The query (0x114 bytes, 0x00487160 from +0x60) is sized by the smaller
// of the attribute array's (+0x84 +0xD0) first two elements (0x006994E7
// mask 0x5 `jp`: the second when strictly smaller) and the first, both
// times the handle's collection +0xE8; its reach +0x10C is the length of
// `from` through the body's (+0x78) rows +0x70..+0x90 scaled by
// +0x84's +0x70..+0x78. Slot +0x34 fills it; its point +0x98 is moved by
// -offset before 0x00488830 is asked with mask 0x10. A hit fills the
// record like 0x00697CE0 does (flags: bits 0 and 2 cleared, 1 set, 7 =
// query +0x108 == 2; +0x5C the length over +0xD0 when that is strictly
// positive, 0x006997D3 mask 0x41 `jne`), posts it at +0x30 through slot
// +0xA4 of +0x48, then puts the query's +0xA4 and point + offset into the
// body's +0x30 and +0x20.
float NFS_THISCALL Resolve_699410(void* self, const float* from,
                                  const float* to, void* contact,
                                  unsigned tag, void* handle,
                                  const float* offset) {
    void* const body = *At<void**>(self, 0x78);
    alignas(4) unsigned char query[0x114];
    ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(query)).FromSource(&At<unsigned char>(self, 0x60));
    float probe[8];
    ::nfs::FillWords(probe, 0, 8);

    void* owner = At<void*>(self, 0x84);
    const float* const first =
        ::nfs::attrib::ArrayGetCount(
            reinterpret_cast<const ::nfs::attrib::Array*>(&At<unsigned char>(owner, 0xd0))) != 0
            ? &At<float>(owner, 0xd8)
            : static_cast<const float*>(
                  ::nfs::Named<ResolveDefaultFn>(&::nfs::attrib::DefaultValuePtr)(4));
    owner = At<void*>(self, 0x84);
    const float* const low =
        ::nfs::attrib::ArrayGetCount(
            reinterpret_cast<const ::nfs::attrib::Array*>(&At<unsigned char>(owner, 0xd0))) != 0
            ? &At<float>(owner, 0xd8)
            : static_cast<const float*>(
                  ::nfs::Named<ResolveDefaultFn>(&::nfs::attrib::DefaultValuePtr)(4));
    owner = At<void*>(self, 0x84);
    const float* const high =
        ::nfs::attrib::ArrayGetCount(
            reinterpret_cast<const ::nfs::attrib::Array*>(&At<unsigned char>(owner, 0xd0))) > 1
            ? &At<float>(owner, 0xdc)
            : static_cast<const float*>(
                  ::nfs::Named<ResolveDefaultFn>(&::nfs::attrib::DefaultValuePtr)(4));
    // 0x006994E7: mask 0x5 `jp` -- the second only when strictly smaller.
    const float chosen = *high < *low ? *high : *low;

    ::nfs::CopyWords(&probe[0], to, 3);
    ::nfs::CopyWords(&probe[3], from, 3);
    const long double reach =
        At<float>(At<void*>(handle, 0x8), 0xe8);
    probe[6] = Narrow699410(static_cast<long double>(chosen) * reach);
    probe[7] = Narrow699410(static_cast<long double>(*first) * reach);

    const long double alongX =
        (static_cast<long double>(probe[5]) * At<float>(body, 0x78) +
         static_cast<long double>(probe[4]) * At<float>(body, 0x74)) +
        static_cast<long double>(probe[3]) * At<float>(body, 0x70);
    const long double alongY =
        (static_cast<long double>(probe[5]) * At<float>(body, 0x88) +
         static_cast<long double>(probe[4]) * At<float>(body, 0x84)) +
        static_cast<long double>(probe[3]) * At<float>(body, 0x80);
    const long double alongZ =
        (static_cast<long double>(probe[5]) * At<float>(body, 0x98) +
         static_cast<long double>(probe[4]) * At<float>(body, 0x94)) +
        static_cast<long double>(probe[3]) * At<float>(body, 0x90);
    void* const scales = At<void*>(self, 0x84);
    const float roundZ = Narrow699410(alongZ);
    const float scaledX = Narrow699410(alongX * At<float>(scales, 0x70));
    const long double scaledY = alongY * At<float>(scales, 0x74);
    const long double scaledZ =
        static_cast<long double>(roundZ) * At<float>(scales, 0x78);
    const float reachSquared = Narrow699410(
        (scaledZ * scaledZ + scaledY * scaledY) +
        static_cast<long double>(scaledX) * scaledX);
    At<float>(query, 0x10c) =
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(reachSquared);

    Slot<ResolveFillFn>(self, 0x34)(self, handle, probe, query);
    const float movedZ = Narrow699410(
        static_cast<long double>(At<float>(query, 0xa0)) - offset[2]);
    const long double movedY =
        static_cast<long double>(At<float>(query, 0x9c)) - offset[1];
    const float movedX = Narrow699410(
        static_cast<long double>(At<float>(query, 0x98)) - offset[0]);
    At<float>(query, 0x98) = movedX;
    At<float>(query, 0xa0) = movedZ;
    At<float>(query, 0x9c) = Narrow699410(movedY);
    if (WorldContactSolver(*reinterpret_cast<CollisionFrame*>(query)).Resolve(
            *reinterpret_cast<WorldContact*>(probe), 16) == 0) {
        return NFS_OBJ(sharedFloatZero);
    }

    const float normalSquared = Narrow699410(
        (static_cast<long double>(At<float>(query, 0xf0)) *
             At<float>(query, 0xf0) +
         static_cast<long double>(At<float>(query, 0xf4)) *
             At<float>(query, 0xf4)) +
        static_cast<long double>(At<float>(query, 0xf8)) *
            At<float>(query, 0xf8));
    const float length =
        Narrow699410(::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
            normalSquared));
    if (contact != nullptr) {
        ::nfs::CopyWords(&At<float>(contact, 0x10), from, 3);
        ::nfs::CopyWords(contact, to, 3);
        void* const seat = &At<unsigned char>(self, 0x48);
        void* const answered = Slot<ResolveGetFn>(seat, 0x4)(seat);
        At<unsigned>(contact, 0x3c) = At<unsigned>(answered, 0x8);
        ::nfs::CopyWords(&At<float>(contact, 0x50), &At<float>(body, 0x20),
                         3);
        At<unsigned>(contact, 0xc) = tag;
        unsigned flags = (At<unsigned>(contact, 0x1c) & 0xfffffffau) | 2u;
        At<unsigned>(contact, 0x1c) = flags;
        At<unsigned>(contact, 0x7c) = At<unsigned>(handle, 0x4);
        const unsigned mark = At<unsigned>(query, 0x108) == 2 ? 0x80u : 0u;
        flags ^= (flags ^ mark) & 0x80u;
        ::nfs::CopyWords(&At<float>(contact, 0x70), &At<float>(query, 0xe4),
                         3);
        At<unsigned>(contact, 0x1c) = flags;
        ::nfs::CopyWords(&At<float>(contact, 0x20), &At<float>(query, 0xd8),
                         3);
        ::nfs::CopyWords(&At<float>(contact, 0x2c), &length, 1);
        // 0x006997D3: mask 0x41 `jne` -- divide only a strictly positive.
        const long double share =
            At<float>(query, 0xd0) > NFS_OBJ(sharedFloatZero)
                ? NFS_OBJ(sharedUnitAndBaseInterface, .unity) /
                      static_cast<long double>(At<float>(query, 0xd0))
                : static_cast<long double>(NFS_OBJ(sharedFloatZero));
        At<unsigned>(contact, 0x6c) = 0;
        At<float>(contact, 0x5c) = share * length;
        float* const moved = &At<float>(contact, 0x30);
        moved[0] = static_cast<long double>(to[0]) - At<float>(body, 0x10);
        moved[1] = static_cast<long double>(to[1]) - At<float>(body, 0x14);
        moved[2] = static_cast<long double>(to[2]) - At<float>(body, 0x18);
        Slot<ResolvePostFn>(seat, 0xa4)(seat, moved, 0);
    }
    ::nfs::CopyWords(&At<float>(body, 0x30), &At<float>(query, 0xa4), 3);
    const float placedX = Narrow699410(
        static_cast<long double>(At<float>(query, 0x98)) + offset[0]);
    const float placedY = Narrow699410(
        static_cast<long double>(At<float>(query, 0x9c)) + offset[1]);
    const float placedZ = Narrow699410(
        static_cast<long double>(At<float>(query, 0xa0)) + offset[2]);
    ::nfs::CopyWords(&At<float>(body, 0x20), &placedX, 1);
    ::nfs::CopyWords(&At<float>(body, 0x24), &placedY, 1);
    ::nfs::CopyWords(&At<float>(body, 0x28), &placedZ, 1);
    return length;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006936f0, nfs::car::GetMatrix_6936f0);
NFS_DIAGNOSTIC_CODE(0x006936f0, nfs::car::GetMatrix_6936f0);
NFS_BIND_CODE(0x00694640, nfs::car::Service_694640);
NFS_DIAGNOSTIC_CODE(0x00694640, nfs::car::Service_694640);
NFS_BIND_CODE(0x00694dd0, nfs::car::Entry_694dd0);
NFS_DIAGNOSTIC_CODE(0x00694dd0, nfs::car::Entry_694dd0);
NFS_BIND_CODE(0x00696950, nfs::car::Construct_696950);
NFS_DIAGNOSTIC_CODE(0x00696950, nfs::car::Construct_696950);
NFS_BIND_CODE(0x00696b40, nfs::car::Append_696b40);
NFS_DIAGNOSTIC_CODE(0x00696b40, nfs::car::Append_696b40);
NFS_BIND_CODE(0x00697120, nfs::car::Forward_697120);
NFS_DIAGNOSTIC_CODE(0x00697120, nfs::car::Forward_697120);
NFS_BIND_CODE(0x00699410, nfs::car::Resolve_699410);
NFS_DIAGNOSTIC_CODE(0x00699410, nfs::car::Resolve_699410);
