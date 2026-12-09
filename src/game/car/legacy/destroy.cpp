#include "game/car/physics/model_lifetime.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/sim/registered_interface.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/containers/link_membership_registry.h"
#include "game/sim/model_object.h"
#include "platform/runtime_cleanup.h"
#include "game/sim/object.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/damage/smackabletrigger.h"
#include "game/world/collision/wcollisionassets.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

namespace nfs::array {
bool ShedUnderLimit(void*, unsigned char wanted);;
using ShedUnderLimitFn = bool(void*, unsigned char wanted);;
}  // namespace nfs::array
namespace nfs::car {
bool NFS_THISCALL CanUse_66a070(void* self);;
using CanUse_66a070Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::car

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::sweep23 {
unsigned char NFS_THISCALL Commit_669f50(void* self);
unsigned char NFS_THISCALL Ready_66a020(void* self);
}  // namespace nfs::sweep23
namespace nfs::world {
}  // namespace nfs::world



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

namespace {
using RegistrationRelease = void NFS_THISCALL(void*);
using AvoidableDelete = void NFS_THISCALL(void*, int);

struct PhysicsModelLifetime {
    PhysicsModel* owner;
    volatile int stage = -1;
};

__attribute__((noipa, force_align_arg_pointer)) void ReleasePhysicsModelCredit(void* payload) {
    auto& lifetime = *static_cast<PhysicsModelLifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    auto* const self = Opaque(lifetime.owner);
    switch (stage) {
    case 3:
        attrib::HandleRelease(self != nullptr ? &self->attributes : nullptr);
        break;
    case 2:
        CodeAt<RegistrationRelease>(0x00667d40u)(
            self != nullptr ? &self->secondaryRegistration : nullptr);
        break;
    case 1:
        CodeAt<RegistrationRelease>(0x006683a0u)(
            self != nullptr ? &self->membership : nullptr);
        break;
    case 0:
        self->model.Destroy();
        break;
    }
}

__attribute__((noipa, force_align_arg_pointer)) void UnwindPhysicsModel(void* payload) {
    if (static_cast<PhysicsModelLifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleasePhysicsModelCredit, UnwindPhysicsModel, payload);
}

__attribute__((noipa, force_align_arg_pointer)) void DestroyPhysicsModelStorage(void* payload) {
    auto& lifetime = *static_cast<PhysicsModelLifetime*>(payload);
    auto& self = *lifetime.owner;
    auto& model = self.model;
    auto& membership = self.membership;
    auto& secondary = self.secondaryRegistration;
    model.object.table = NFS_AT(rdata_008A9950, 0xa4);
    model.object.taskInterface.table = NFS_AT(rdata_008A9950, 0x9c);
    model.attachmentInterface.table = NFS_AT(rdata_008A9950, 0x80);
    model.modelInterface.table = NFS_AT(rdata_008A9950);
    model.enrollmentInterface.table = NFS_AT(rdata_008A98D0, 0x74);
    membership.table = NFS_AT(rdata_008A98D0, 0x58);
    secondary.table = NFS_AT(rdata_008A9950, 0xc8);
    lifetime.stage = 3;
    sim::ModelObject::ReleaseHeldSound(&model);
    if (auto* const trigger = self.trigger) {
        trigger->Destroy();
        memory::FastMem::Global().Free(trigger, sizeof(*trigger), nullptr);
        self.trigger = nullptr;
    }
    model.ClearResourceOwners();
    if (void* const avoidable = self.avoidable) {
        Slot<AvoidableDelete>(avoidable, 0)(avoidable, 1);
        self.avoidable = nullptr;
    }
    if ((self.registrationFlags & 1u) != 0) {
        containers::LinkMembershipRegistry::RemoveFirst(&membership);
        self.registrationFlags = self.registrationFlags & 0xfeu;
    }
    lifetime.stage = 2;
    attrib::HandleRelease(&self.attributes);
    const unsigned baseTable =
        NFS_AT(sharedUnitAndBaseInterface, offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
    secondary.table = baseTable;
    void* const secondaryRegistry = secondary.registry;
    lifetime.stage = 1;
    stl::SortedRemoveValue8(secondaryRegistry, &secondary);
    membership.table = baseTable;
    void* const membershipRegistry = membership.registry;
    lifetime.stage = 0;
    stl::SortedRemoveValue8(membershipRegistry, &membership);
    lifetime.stage = -1;
    model.Destroy();
}
}  // namespace

// 67B970: each member credit is retired before its normal destructor call.
void PhysicsModel::Destroy() {
    PhysicsModelLifetime lifetime{this};
    platform::RunWithRuntimeCleanup(DestroyPhysicsModelStorage, UnwindPhysicsModel, &lifetime);
}

void NFS_THISCALL PhysicsModel::DestroyEntry(PhysicsModel* self) {
    self->Destroy();
}

// The flags byte belongs to the native caller and is read after destruction.
PhysicsModel* PhysicsModel::DeleteIncoming(
        PhysicsModel* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0 && Opaque(self) != nullptr)
        memory::FastMem::Global().Free(self, sizeof(*self), nullptr);
    return self;
}

PhysicsModel* NFS_THISCALL PhysicsModel::DeleteEntry(PhysicsModel*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DeleteIncoming) : "memory");
}

template <unsigned Offset>
__attribute__((naked, noipa))
static PhysicsModel* NFS_THISCALL DeletePhysicsModelInterface(void*, unsigned) {
    asm volatile("sub %0,%%ecx\n\tjmp %P1"
                 : : "i"(Offset), "i"(&PhysicsModel::DeleteEntry));
}

// 0x00670A30. Thiscall (self, dt), `ret 0x4`. When 0x0066A020 says no,
// the countdown +0xEC is reset to 0.125 and nothing else happens; while
// it is still positive (mask 0x41 with `jne`: strictly greater than the
// zero at 0x00890968) it runs down by dt. Otherwise, unless 0x00669F50
// says to wait, the pending object +0x104 is dealt with: when 0x0066A070
// agrees, it is either handed through 0x00629C40 (byte +0x100 set and the
// part +0x114 answering yes at slot 0x5C; the result is told at slot
// 0x08) or through 0x0066EDF0, whose result gets the 0x40-byte block the
// interface at +0x2C fills (slot 0x64) at its slot 0x04 with 1 before
// the interface takes the object at slot 0x10. When 0x0066A070 does not
// agree, the object is told at slot 0x60 unless byte +0x111 is set. A
// hand-over that went through forgets +0x104; slot 0x08 of the interface
// at +0x2C closes every path past the countdown.
// 0x0066A070 answers with the body's type; the other seats keep theirs.
using PendingAsk66a070Fn = bool NFS_THISCALL (void* self);
using PendingAskFn = unsigned char NFS_THISCALL(void* self);
using PendingPlainFn = void NFS_THISCALL(void* self);
using PendingFillFn = void NFS_THISCALL(void* self, void* block);
using PendingTakeFn = void NFS_THISCALL(void* self, void* block, int flag);
using PendingHandFn = void NFS_THISCALL(void* self, void* object);

void NFS_THISCALL UpdatePending_670a30(void* self, float dt) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (::nfs::Named<PendingAskFn>(&::nfs::sweep23::Ready_66a020)(self) == 0) {
        At<float>(at, 0xec) = 0.125f;
        return;
    }
    if (At<float>(at, 0xec) > NFS_OBJ(sharedFloatZero)) {
        At<float>(at, 0xec) = At<float>(at, 0xec) - dt;
        return;
    }
    if (::nfs::Named<PendingAskFn>(&::nfs::sweep23::Commit_669f50)(self) != 0)
        return;
    bool handed = false;
    if (At<void*>(at, 0x104) != nullptr &&
        ::nfs::Named<::nfs::car::CanUse_66a070Fn>(&::nfs::car::CanUse_66a070)(self) != 0) {
        void* const part = At<void*>(at, 0x114);
        void* result;
        if (At<unsigned char>(at, 0x100) != 0 && part != nullptr &&
            Slot<PendingAskFn>(part, 0x5c)(part) != 0) {
            if (static_cast<::nfs::sim::RegisteredInterface*>(At<void*>(at, 0x104))->FindAndPublishKey(
                ::nfs::CodeAddress(0x00620fe0u), &result) != 0) {
                Slot<PendingPlainFn>(result, 0x8)(result);
                handed = true;
            }
        } else if (static_cast<::nfs::sim::RegisteredInterface*>(At<void*>(at, 0x104))->FindAndPublishKey(
            ::nfs::CodeAddress(0x00667d30u), &result) != 0) {
            unsigned char block[0x40];
            void* const face = at + 0x2c;
            Slot<PendingFillFn>(face, 0x64)(face, block);
            Slot<PendingTakeFn>(result, 0x4)(result, block, 1);
            Slot<PendingHandFn>(face, 0x10)(face, At<void*>(at, 0x104));
            handed = true;
        }
    } else {
        void* const object = At<void*>(at, 0x104);
        if (object != nullptr && At<unsigned char>(at, 0x111) == 0) {
            Slot<PendingPlainFn>(object, 0x60)(object);
            handed = true;
        }
    }
    if (handed)
        At<void*>(at, 0x104) = nullptr;
    void* const face = at + 0x2c;
    Slot<PendingPlainFn>(face, 0x8)(face);
}
// 0x00684C60. Thiscall, no stack words, `ret`, answers a byte. No unless
// the part +0x114 exists, byte +0x111 is clear and 0x006ED390 accepts
// what the interface at +0x2C answers at slot 0x60 with 1. Then the body
// its slot 0x54 answers gives three vectors (slots 0x20, 0x24, 0x28) and
// two floats (slots 0x14, 0x18, narrowed as the original stores them);
// the part's matrix (slot 0xA4) is copied by `rep movs`, and a 0x28-byte
// builder on the stack (0x0066FD50) makes from all of them a key of three
// words. 0x00684BB0 then gets the global word at 0x0092C5E0 and the hash
// of the name at 0x008AA4CC, each by address, and the key by value; the
// fourth key word MSVC leaves unwritten and 0x00684BB0 never reads, so it
// is given null here, as sweep685240.cpp does. The answer is 1.
// Slot 0x60 takes no argument: the `push 0x1` at 0x00684C85 is the flag of
// 0x006ED390, scheduled early, and the `add esp,0x8` at 0x00684C92 removes
// both of its words. Given to the slot, the word was never popped and the
// frame came back four bytes low, so the final `ret` jumped into the stack.
using SpawnSlotFn = void* NFS_THISCALL(void* self);
using SpawnCheckFn = bool (void* object, unsigned char flag);
using SpawnGetFn = void* NFS_THISCALL(void* self);
using SpawnVectorFn = const unsigned* NFS_THISCALL(void* self);
using SpawnFloatFn = long double NFS_THISCALL(void* self);
using SpawnHashFn = unsigned(const char* text);
using SpawnBuildFn = const unsigned* NFS_THISCALL(
    void* self, const unsigned* first, const unsigned* second,
    const unsigned* third, const void* matrix, float a, float b);
using SpawnCreateFn = void NFS_THISCALL(void* self, const unsigned* pair,
                                        const unsigned* slot, unsigned hash,
                                        unsigned tag, const void* owner,
                                        const void* alias);

unsigned char NFS_THISCALL SpawnFromPart_684c60(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (At<void*>(at, 0x114) == nullptr || At<unsigned char>(at, 0x111) != 0)
        return 0;
    void* const face = at + 0x2c;
    if (::nfs::Named<::nfs::array::ShedUnderLimitFn>(&::nfs::array::ShedUnderLimit)(
            Slot<SpawnSlotFn>(face, 0x60)(face), 1) == 0)
        return 0;
    void* const body = Slot<SpawnGetFn>(face, 0x54)(face);
    unsigned first[3];
    unsigned second[3];
    unsigned third[3];
    const unsigned* source = Slot<SpawnVectorFn>(body, 0x20)(body);
    first[0] = source[0];
    first[1] = source[1];
    first[2] = source[2];
    source = Slot<SpawnVectorFn>(body, 0x24)(body);
    second[0] = source[0];
    second[1] = source[1];
    second[2] = source[2];
    source = Slot<SpawnVectorFn>(body, 0x28)(body);
    third[0] = source[0];
    third[1] = source[1];
    third[2] = source[2];
    volatile float slotA = Slot<SpawnFloatFn>(body, 0x14)(body);
    volatile float slotB = Slot<SpawnFloatFn>(body, 0x18)(body);
    void* const part = At<void*>(at, 0x114);
    unsigned matrix[0x10];
    ::nfs::CopyWords(matrix, Slot<SpawnGetFn>(part, 0xa4)(part), 0x10u);
    unsigned hash = ::nfs::Named<SpawnHashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(simpleRigidBodyFactoryName)));
    const float a = slotA;
    const float b = slotB;
    unsigned pair = NFS_OBJ(bss_0092C5E0);
    alignas(4) unsigned char builder[0x28];
    const unsigned* const key = ::nfs::CodeAt<SpawnBuildFn>(0x0066fd50u)(
        builder, first, second, third, matrix, a, b);
    ::nfs::CodeAt<SpawnCreateFn>(0x00684bb0u)(self, &pair, &hash, key[0], key[1],
                                       reinterpret_cast<const void*>(key[2]),
                                       nullptr);
    return 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067b970, nfs::car::PhysicsModel::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0067b970, nfs::car::PhysicsModel::DestroyEntry);
NFS_BIND_CODE(0x00670a30, nfs::car::UpdatePending_670a30);
NFS_DIAGNOSTIC_CODE(0x00670a30, nfs::car::UpdatePending_670a30);
NFS_BIND_CODE(0x00684c60, nfs::car::SpawnFromPart_684c60);
NFS_DIAGNOSTIC_CODE(0x00684c60, nfs::car::SpawnFromPart_684c60);

NFS_BIND_CODE(0x0067f700, nfs::car::PhysicsModel::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0067f700, nfs::car::PhysicsModel::DeleteEntry);
NFS_BIND_CODE(0x006726f0, nfs::car::DeletePhysicsModelInterface<0x08>);
NFS_DIAGNOSTIC_CODE(0x006726f0, nfs::car::DeletePhysicsModelInterface<0x08>);
NFS_BIND_CODE(0x00672700, nfs::car::DeletePhysicsModelInterface<0x2c>);
NFS_DIAGNOSTIC_CODE(0x00672700, nfs::car::DeletePhysicsModelInterface<0x2c>);
NFS_BIND_CODE(0x00672710, nfs::car::DeletePhysicsModelInterface<0x34>);
NFS_DIAGNOSTIC_CODE(0x00672710, nfs::car::DeletePhysicsModelInterface<0x34>);
NFS_BIND_CODE(0x00672720, nfs::car::DeletePhysicsModelInterface<0x40>);
NFS_DIAGNOSTIC_CODE(0x00672720, nfs::car::DeletePhysicsModelInterface<0x40>);
NFS_BIND_CODE(0x00672730, nfs::car::DeletePhysicsModelInterface<0x94>);
NFS_DIAGNOSTIC_CODE(0x00672730, nfs::car::DeletePhysicsModelInterface<0x94>);
NFS_BIND_CODE(0x00672750, nfs::car::DeletePhysicsModelInterface<0x9c>);
NFS_DIAGNOSTIC_CODE(0x00672750, nfs::car::DeletePhysicsModelInterface<0x9c>);
