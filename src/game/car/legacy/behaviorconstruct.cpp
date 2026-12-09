#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/containers/link_membership_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/model_object.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/car/legacy/class_008a9e7c.h"
#include "game/sim/legacy/sim_model.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::sim {
unsigned NFS_THISCALL FlagsWithBit26_6eec10(const void* self);;
using FlagsWithBit26_6eec10Fn = unsigned NFS_THISCALL(const void* self);;
}  // namespace nfs::sim
namespace nfs::world {
unsigned NFS_THISCALL Notify_728920(void* self);;
using Notify_728920Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::world

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void NFS_THISCALL Reset_6778f0(void* self);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::car {
void* RecordAt_723c90(unsigned index);
}  // namespace nfs::car
namespace nfs::sim {
void NFS_THISCALL PostOnce_6f4620(void* self, unsigned hash, const void* description);
}  // namespace nfs::sim
namespace nfs::world {
}  // namespace nfs::world



// Construct, zPhysics.obj.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The address of a sub-object, the way the original computes it: a null base
// stays null. `this` is never null here and neither is the fourth argument at
// the three call sites, but the tests are in the body (0x006722DC,
// 0x0067230D, 0x00672340) and cost nothing to keep.
void* Shift(void* base, unsigned offset) {
    return base != nullptr ? static_cast<unsigned char*>(base) + offset
                           : nullptr;
}

// The sorted map of handlers at this+0x10, and the two entries put into it.
// The keys are the addresses of the two handlers themselves.
constexpr unsigned kHandlerMapAt   = 0x10u;
constexpr unsigned kFirstHandlerAt = 0x94u;
constexpr unsigned kFirstKey       = 0x004039d0u;
constexpr unsigned kSecondHandlerAt = 0x9cu;
constexpr unsigned kSecondKey      = 0x00667d30u;

// The vtable every handler sub-object starts with, and the ones each of the
// two ends with. The first of the pair is written twice more -- 0x0067233A
// gives it the vtable of an intermediate class and 0x006723B1 the final one.
constexpr auto kHandlerBaseVtable = NFS_DATA_LOCATION(sharedUnitAndBaseInterface, 0x4);
constexpr auto kFirstMidVtable = NFS_DATA_LOCATION(physicsObjectSecondaryDispatch);
constexpr auto kFirstFinalVtable = NFS_DATA_LOCATION(rdata_008A98D0, 0x58);
constexpr auto kSecondFinalVtable = NFS_DATA_LOCATION(rdata_008A9950, 0xc8);

// The seven slots of the most-derived class, 0x0067238F..0x006723B1.
constexpr auto kSelfVtable = NFS_DATA_LOCATION(rdata_008A9950, 0xa4);
constexpr auto kVtableAt08 = NFS_DATA_LOCATION(rdata_008A9950, 0x9c);
constexpr auto kVtableAt2C = NFS_DATA_LOCATION(rdata_008A9950, 0x80);
constexpr auto kVtableAt34 = NFS_DATA_LOCATION(rdata_008A9950);
constexpr auto kVtableAt40 = NFS_DATA_LOCATION(rdata_008A98D0, 0x74);

// The handle this object keeps, and the block of four words copied into the
// sixteen bytes behind it.
constexpr unsigned kHandleAt   = 0xa4u;
constexpr unsigned kQuadAt     = 0xb8u;

// The scalar fields, 0x006723F5..0x00672430.
constexpr unsigned kHolderAt  = 0xc8u;
constexpr unsigned kOwnerAt   = 0xccu;
constexpr unsigned kZeroAtD0  = 0xd0u;
constexpr unsigned kZeroAtD4  = 0xd4u;
constexpr unsigned kFlagsAt   = 0xdau;
constexpr unsigned kZeroAtE0  = 0xe0u;

// The bit of the field at +0xDA the tail sets, and the two fields the task
// record takes from the object.
constexpr unsigned short kBuiltBit = 1u;
constexpr unsigned kSubObjectAt34 = 0x34u;

// The head of the record handed to 0x006F4620, and the identifier that goes
// with it.
constexpr auto kRecordHead = NFS_DATA_LOCATION(rdata_008A94B8);
constexpr unsigned kRecordId   = 0x804c146eu;

// Both attributes are one byte wide -- the size handed to the default at
// 0x006724B7, 0x006724E2 and 0x00672515 is 1. Neither hash is in
// data/hash_names.txt.
constexpr unsigned kFirstQuestion  = 0x6e4de905u;
constexpr unsigned kSecondQuestion = 0xe9d83d0cu;
constexpr unsigned kByteRecord     = 1u;

using InsertFn        = void* NFS_THISCALL(void*, unsigned, const void*);
using BindByKeyFn     = CollectionHandle* NFS_THISCALL(CollectionHandle*,
                                                       unsigned, unsigned,
                                                       void*);
using FlagsFn         = unsigned NFS_THISCALL(void*);
using MakeTaskFn      = void NFS_THISCALL(void*, unsigned, const void*);
using MarkFn          = void NFS_THISCALL(void*, int);
using GetValueFn      = void* NFS_THISCALL(void*, unsigned, int);
using DefaultValueFn  = void*(unsigned);
using ReleaseFn       = void NFS_THISCALL(CollectionHandle*);

// The three questions are asked the same way: read the attribute, and where
// the collection does not carry it read the class default instead
// (0x006724B3, 0x006724DE, 0x00672511).
const unsigned char* AskByte(void* handle, unsigned key) {
    const void* value =
        ::nfs::Named<GetValueFn>(&::nfs::attrib::GetValuePtr)(handle, key, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(kByteRecord);
    }
    return static_cast<const unsigned char*>(value);
}

}  // namespace

void* NFS_THISCALL Construct_6722c0(void* self, void* owner, void* unknown_08,
                                    void* unknown_0c, void* unknown_10,
                                    unsigned collection_key, void* holder,
                                    unsigned short kind,
                                    unsigned char build_task) {
    auto* const obj = static_cast<::nfs::sim::Sim_Model*>(self);
    // 0x00672308. The base takes the fourth argument's sub-object at +0x34,
    // the second and third arguments as they came, and a constant 6.
    ::nfs::sim::ModelObject::Initialize(self, Shift(unknown_10, 0x34u),
        reinterpret_cast<unsigned>(unknown_08), reinterpret_cast<unsigned>(unknown_0c), 6u);

    // 0x00672326. The handler is filled in, registered under its own address
    // and only then given its real vtable -- the registration may throw, and
    // the base vtable is what the unwind funclet expects to find.
    void* const first = Shift(self, kFirstHandlerAt);
    At<unsigned>(first, 0x0u) = NFS_LOCATION_ADDRESS(kHandlerBaseVtable);
    At<void*>(first, 0x4u) = Shift(self, kHandlerMapAt);
    ::nfs::CodeAt<InsertFn>(0x005d7930u)(Shift(self, kHandlerMapAt),
                                         CodeAddress(kFirstKey),
                                         first);
    At<unsigned>(first, 0x0u) = NFS_LOCATION_ADDRESS(kFirstMidVtable);

    // 0x00672356, the same for the second.
    void* const second = Shift(self, kSecondHandlerAt);
    At<unsigned>(second, 0x0u) = NFS_LOCATION_ADDRESS(kHandlerBaseVtable);
    At<void*>(second, 0x4u) = Shift(self, kHandlerMapAt);
    ::nfs::CodeAt<InsertFn>(0x005d7930u)(Shift(self, kHandlerMapAt),
                                         CodeAddress(kSecondKey),
                                         second);

    // 0x00672384. The handle the object keeps for itself.
    ::nfs::CodeAt<BindByKeyFn>(0x006698a0u)(
        &At<CollectionHandle>(self, kHandleAt), collection_key, 0, nullptr);

    // 0x00672389, after the bind and not before it.
    At<unsigned>(second, 0x0u) = NFS_LOCATION_ADDRESS(kSecondFinalVtable);

    obj->field_0  = NFS_LOCATION_ADDRESS(kSelfVtable);
    obj->field_8  = NFS_LOCATION_ADDRESS(kVtableAt08);
    obj->field_2c = NFS_LOCATION_ADDRESS(kVtableAt2C);
    obj->field_34 = NFS_LOCATION_ADDRESS(kVtableAt34);
    obj->field_40 = NFS_LOCATION_ADDRESS(kVtableAt40);
    At<unsigned>(self, kFirstHandlerAt) = NFS_LOCATION_ADDRESS(kFirstFinalVtable);

    // 0x006723BB. Four words out of the image, one at a time.
    At<unsigned>(self, kQuadAt + 0x0u) = ::nfs::math::vectorConstants.zeroWords[0];
    At<unsigned>(self, kQuadAt + 0x4u) = ::nfs::math::vectorConstants.zeroWords[1];
    At<unsigned>(self, kQuadAt + 0x8u) = ::nfs::math::vectorConstants.zeroWords[2];
    At<unsigned>(self, kQuadAt + 0xcu) = ::nfs::math::vectorConstants.zeroWords[3];

    // Both slots are read back as words when the record below is built
    // (0x00672459, 0x0067245F), so both are written as words here.
    At<unsigned>(self, kHolderAt) = reinterpret_cast<unsigned>(holder);
    At<unsigned>(self, kOwnerAt)  = reinterpret_cast<unsigned>(owner);
    At<unsigned>(self, kZeroAtD0) = 0u;
    At<unsigned>(self, kZeroAtD4) = 0u;
    obj->field_d8  = kind;
    // The original narrows the reads and the set of this field to a byte
    // (0x006724F1 and 0x00672533) and writes it whole here (0x0067241F). One
    // type for all three keeps the field out of the strict-aliasing question;
    // the wider `or` writes +0xDB back with the value it already holds.
    At<unsigned short>(self, kFlagsAt) = 0u;
    obj->field_dc = 0xffffffffu;
    At<unsigned>(self, kZeroAtE0) = 0u;

    // 0x00672436. A second handle, on the same collection, for the two
    // questions below; it is released at 0x00672543 before the return.
    CollectionHandle asked;
    ::nfs::CodeAt<BindByKeyFn>(0x006698a0u)(&asked, collection_key, 0, nullptr);

    // 0x00672446. The eighth argument decides whether the object gets
    // whatever 0x006F4620 keeps at this+0x80.
    if (build_task != 0) {
        const unsigned count = obj->field_58;
        const unsigned flags = ::nfs::Named<::nfs::sim::FlagsWithBit26_6eec10Fn>(&::nfs::sim::FlagsWithBit26_6eec10)(
            Shift(self, kSubObjectAt34));

        unsigned record[6];
        record[0] = NFS_LOCATION_ADDRESS(kRecordHead);
        record[1] = At<unsigned>(self, kOwnerAt);
        record[2] = flags;
        record[3] = count;
        record[4] = At<unsigned>(self, kHolderAt);
        record[5] = obj->field_d8;

        ::nfs::Named<MakeTaskFn>(&::nfs::sim::PostOnce_6f4620)(self, kRecordId, record);
    }

    // 0x006724A4.
    if (*AskByte(&asked, kFirstQuestion) != 0) {
        ::nfs::CodeAt<MarkFn>(0x00672220u)(self, 1);
    }

    // 0x006724CF. The second question is asked twice: once of the handle
    // bound here and, when the object has not been through this already,
    // once of the handle the object keeps.
    if (*AskByte(&asked, kSecondQuestion) != 0 &&
        (At<unsigned short>(self, kFlagsAt) & kBuiltBit) == 0) {
        if (*AskByte(&At<CollectionHandle>(self, kHandleAt),
                     kSecondQuestion) != 0) {
            ::nfs::containers::LinkMembershipRegistry::Insert(
                Shift(self, kFirstHandlerAt));
            At<unsigned short>(self, kFlagsAt) |= kBuiltBit;
        }
    }

    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&asked);
    return self;
}

}  // namespace nfs::attrib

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

}  // namespace

struct SceneryPlacementSource {
    unsigned char unknown00[0x30];
    int unknown30;
};
static_assert(offsetof(SceneryPlacementSource, unknown30) == 0x30);

// 0x0067BE00 is slot +0x0C of the table installed by 0x0067BC20 below.
int NFS_THISCALL Class_008A9E7C::ReadSceneryValue(
    const sim::RegisteredInterface* registration) {
    const auto ownerAddress = reinterpret_cast<unsigned>(registration) -
        offsetof(Class_008A9E7C, sceneryRegistration);
    auto* const owner = reinterpret_cast<const volatile Class_008A9E7C*>(ownerAddress);
    auto* const source = static_cast<const volatile SceneryPlacementSource*>(owner->field_f0);
    return source != nullptr ? source->unknown30 : -1;
}

// 0x0067BC20, 372 bytes. A most-derived constructor over 0x006722C0. The
// resource of the source's +0x2C (0x00723C90, cdecl) leads through its
// first short (0x00723D80, cdecl) to a record: the entry of the second
// short in the table at +0x20 (64 bytes each) names by its short +0x3E a
// row of the table at +0x18 (72 bytes each), whose +0x44 is taken; any
// zero on the way gives zero. The key comes from 0x0066B730 (thiscall on
// the source, `ret 0x4`, writes one word). The base 0x006722C0 (thiscall,
// `ret 0x20`) gets the key, the second argument, the hash 0x9756DF79, 0,
// the third argument, the record and two zeros. A handler at +0xE4 is
// registered into the map at +0x10 under 0x00620FE0 (0x005D7930,
// thiscall, `ret 0x8`), the eight vtables are set, the source lands in
// +0xF0 and +0xEC becomes 1. Without the fourth argument 0x006778F0
// (thiscall, bare `ret`) runs; with it the resource, when there is one,
// gets bit 0x10 of +0x4 and 0x00728920 (thiscall, bare `ret`), and +0xEC
// goes back to 0. The live count at 0x0092617C grows and `this` is the
// answer. thiscall, four stack words, `ret 0x10`.
void* NFS_THISCALL Construct_67bc20(void* self, void* source,
                                    unsigned second, unsigned third,
                                    unsigned char plain) {
    auto* const obj = static_cast<Class_008A9E7C*>(self);
    using FindFn = void* (unsigned key);
    using TypeFn = void* (int index);
    using KeyFn = void NFS_THISCALL(void* source, unsigned* key);
    using BaseFn = void* NFS_THISCALL(void* self, unsigned key,
                                      unsigned second, unsigned hash,
                                      unsigned zero, unsigned third,
                                      unsigned record, unsigned kind,
                                      unsigned build);
    using AddFn = void NFS_THISCALL(void* map, unsigned key, void* handler);
    using PlainFn = void NFS_THISCALL(void* self);
    // 0x00728920 answers in eax; the named seat drops it.
    using Plain728920Fn = unsigned NFS_THISCALL(void* self);

    unsigned record = 0;
    void* const resource =
        ::nfs::Named<FindFn>(&::nfs::car::RecordAt_723c90)(At<unsigned>(source, 0x2c));
    if (resource != nullptr) {
        void* const type = ::nfs::CodeAt<TypeFn>(0x00723d80u)(
            At<short>(resource, 0x0));
        if (type != nullptr) {
            const unsigned entry =
                (static_cast<unsigned>(At<short>(resource, 0x2)) << 6) +
                At<unsigned>(type, 0x20);
            if (entry != 0) {
                const unsigned row =
                    At<unsigned>(type, 0x18) +
                    static_cast<unsigned>(
                        *reinterpret_cast<const short*>(entry + 0x3e)) *
                        72u;
                if (row != 0) {
                    record = *reinterpret_cast<const unsigned*>(row + 0x44);
                }
            }
        }
    }
    unsigned key;
    ::nfs::CodeAt<KeyFn>(0x0066b730u)(source, &key);
    ::nfs::CodeAt<BaseFn>(0x006722c0u)(self, key, second, 0x9756df79u, 0u,
                                       third, record, 0u, 0u);
    void* const map =
        self != nullptr ? static_cast<unsigned char*>(self) + 0x10 : nullptr;
    auto& handler = obj->sceneryRegistration;
    handler.table = NFS_AT(sharedUnitAndBaseInterface, offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    handler.registry = map;
    ::nfs::CodeAt<AddFn>(0x005d7930u)(map, CodeAddress(0x00620fe0u), &handler);
    handler.table = NFS_AT(sceneryObjectRegistrationDispatch);
    obj->field_ec = 1;
    obj->field_0 = NFS_AT(sceneryPhysicsPrimaryDispatch);
    obj->field_8 = NFS_AT(sceneryPhysicsMember08Dispatch);
    obj->field_2c = NFS_AT(sceneryPhysicsMember2CDispatch);
    obj->field_34 = NFS_AT(sceneryPhysicsMember34Dispatch);
    obj->field_40 = NFS_AT(rdata_008A9CB8, 0x114);
    At<unsigned>(self, 0x94) = NFS_AT(rdata_008A9CB8, 0xf8);
    obj->field_9c = NFS_AT(rdata_008A9CB8, 0xf0);
    handler.table = NFS_AT(rdata_008A9CB8, 0xd8);
    obj->field_f0 = source;
    if (plain == 0) {
        ::nfs::Named<PlainFn>(&::nfs::attrib::Reset_6778f0)(self);
    } else {
        void* const again =
            ::nfs::Named<FindFn>(&::nfs::car::RecordAt_723c90)(At<unsigned>(source, 0x2c));
        if (again != nullptr) {
            At<unsigned char>(again, 0x4) |= 0x10;
            ::nfs::Named<::nfs::world::Notify_728920Fn>(&::nfs::world::Notify_728920)(again);
        }
        obj->field_ec = 0;
    }
    ++Global<int>(NFS_AT(bss_0092617C));
    return self;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006722c0, nfs::attrib::Construct_6722c0);
NFS_DIAGNOSTIC_CODE(0x006722c0, nfs::attrib::Construct_6722c0);
NFS_BIND_CODE(0x0067bc20, nfs::car::Construct_67bc20);
NFS_DIAGNOSTIC_CODE(0x0067bc20, nfs::car::Construct_67bc20);
NFS_BIND_CODE(0x0067BE00, nfs::car::Class_008A9E7C::ReadSceneryValue);
NFS_DIAGNOSTIC_CODE(0x0067BE00, nfs::car::Class_008A9E7C::ReadSceneryValue);
