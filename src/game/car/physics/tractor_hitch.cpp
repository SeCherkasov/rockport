#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/car/physics/rigidbody.h"
#include "game/message/events/vehicle_events.h"
#include "game/car/physics/articulation_binding.h"
#include "game/car/physics/rbtractor.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/hash.h"
#include "game/message/events/arena.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::world {
void* Lookup_6813b0(unsigned);
}
namespace nfs::car {

namespace {

using Word = unsigned __attribute__((may_alias));
using InstanceFn = void* NFS_THISCALL(void*);
using ActionFn = void NFS_THISCALL(void*);
using SwitchFn = void NFS_THISCALL(void*, unsigned);

void* Offset(void* object, unsigned displacement) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + displacement);
}

template <class T>
T Read(void* object, unsigned displacement) {
    return *reinterpret_cast<const volatile T*>(Offset(object, displacement));
}

template <class Fn>
Fn* Method(void* object, unsigned displacement) {
    void* const table = Read<void*>(object, 0);
    return Read<Fn*>(table, displacement);
}

// The hitch interface is +0x194 from the SimObject receiver. Its fields
// are separate from the existing interface-relative placement view.
struct __attribute__((may_alias)) HitchState {
    const void* volatile table;
    unsigned char unk_04[0x0c];
    void* volatile trailer;
    unsigned char unk_14[4];
    void* volatile task;
    unsigned char volatile attached;
    unsigned char unk_1d[3];
    float ownerAnchor[3];
    float trailerAnchor[3];

    void* Object() { return Offset(this, 0u - 0x194u); }
    void Attach();
    void Detach(volatile unsigned* originalWord);
    void EnsureTask();
    void RemoveTask();
    void PublishDetached(bool trailerEvent, volatile unsigned* originalWord);
};
static_assert(offsetof(HitchState, trailer) == 0x10);
static_assert(offsetof(HitchState, task) == 0x18);
static_assert(offsetof(HitchState, attached) == 0x1c);
static_assert(offsetof(HitchState, ownerAnchor) == 0x20);
static_assert(offsetof(HitchState, trailerAnchor) == 0x2c);
static_assert(sizeof(HitchState) == 0x38);

struct DetachedEvent {
    HitchState* hitch;
    bool trailerEvent;
    volatile unsigned* allocationCell;
    unsigned char volatile credit;

    static void Construct(void* payload);
    static void Release(void* payload);
    static void Retire(const volatile unsigned* allocation)
        __attribute__((noipa, optimize("no-omit-frame-pointer")));
};

void TouchInstance(void* object) {
    void* const instance = Method<InstanceFn>(object, 0x48)(object);
    void* const record = Read<void*>(instance, 8);
    world::Lookup_6813b0(Read<Word>(record, 0x18));
}

void HitchState::Attach() {
    void* const initialTrailer = trailer;
    if (initialTrailer == nullptr || attached != 0) return;
    void* const jointInterface = stl::SortedFindValue8(
        Read<void*>(initialTrailer, 4), CodeAddress(0x00620c50u));
    if (jointInterface == nullptr) return;

    const unsigned name = HashString(reinterpret_cast<const char*>(
        kFifthWheelHitchName.Address()));
    TouchInstance(Read<void*>(this, 0u - 0x5cu));
    TouchInstance(trailer);
    void* const articulation = Object() == nullptr
        ? nullptr : Offset(this, 0u - 0x12cu);
    const unsigned char result = ArticulationRegistry::BuildNamedHitch(
        articulation, name, jointInterface, name, ownerAnchor, trailerAnchor, 0);
    attached = result;
    if (result != 0) Method<ActionFn>(this, 0x0c)(this);
}

void HitchState::EnsureTask() {
    if (task != nullptr) return;
    unsigned key = HashString(reinterpret_cast<const char*>(NFS_AT(physicsTaskName)));
    task = static_cast<sim::SimObject*>(Object())->AddTask(&key, 0x3dcccccdu, 0, 0);
}

void DetachedEvent::Construct(void* payload) {
    auto& event = *static_cast<DetachedEvent*>(payload);
    void* allocation = message::EventArena::Allocate(12);
    *event.allocationCell = reinterpret_cast<unsigned>(allocation);
    asm volatile("" : "+r"(allocation) : : "memory");
    event.credit = 1;
    if (allocation != nullptr) {
        void* const subject = event.trailerEvent
            ? event.hitch->trailer : Offset(event.hitch, 0u - 0x14cu);
        void* const instance = Method<InstanceFn>(subject, 4)(subject);
        message::JointDetachedEvent::Initialize(
            static_cast<message::JointDetachedEvent*>(allocation), Read<Word>(instance, 8));
    }
    event.credit = 0;
}

void DetachedEvent::Retire(const volatile unsigned* allocation) {
    const volatile unsigned frameAnchor = 0;
    // Each native funclet leaves the size word pending while the arena
    // accounting provider consumes the freshly reloaded allocation pointer.
    asm volatile(
        "lea %[frame], %%eax\n\tpushl $12\n\tmovl (%%esi), %%eax\n\t"
        "pushl %%eax\n\tcall %P[account]\n\taddl $8, %%esp"
        :
        : [frame] "m"(frameAnchor), "S"(allocation),
          [account] "i"(&message::EventArena::Account)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void DetachedEvent::Release(void* payload) {
    auto& event = *static_cast<DetachedEvent*>(payload);
    if (event.credit != 0) {
        event.credit = 0;
        Retire(event.allocationCell);
    }
}

void HitchState::PublishDetached(bool trailerEvent, volatile unsigned* originalWord) {
    DetachedEvent event{this, trailerEvent, originalWord, 0};
    platform::RunWithRuntimeCleanup(DetachedEvent::Construct, DetachedEvent::Release, &event);
}

void HitchState::Detach(volatile unsigned* originalWord) {
    if (attached == 0) return;
    void* const initialTrailer = trailer;
    if (initialTrailer == nullptr) return;
    void* const jointInterface = stl::SortedFindValue8(
        Read<void*>(initialTrailer, 4), CodeAddress(0x00403f90u));
    if (jointInterface != nullptr) {
        Method<SwitchFn>(jointInterface, 0x1c)(jointInterface, 0);
        Method<SwitchFn>(jointInterface, 0x24)(jointInterface, 0);
    }
    void* const articulation = Object() == nullptr
        ? nullptr : Offset(this, 0u - 0x134u);
    ArticulationRegistry::Release(articulation);
    attached = 0;
    PublishDetached(false, originalWord);
    PublishDetached(true, originalWord);
}

void HitchState::RemoveTask() {
    void* const currentTask = task;
    if (currentTask == nullptr) return;
    static_cast<sim::SimObject*>(Object())->RemoveTask(currentTask);
    task = nullptr;
}

}  // namespace

void RBTractor::SetHitchIncoming(void* secondary, volatile unsigned* originalWord) {
    const unsigned char attach = *reinterpret_cast<const volatile unsigned char*>(originalWord);
    auto& hitch = *static_cast<HitchState*>(secondary);
    if (attach != 0) {
        hitch.Attach();
        hitch.EnsureTask();
    } else {
        hitch.Detach(originalWord);
        hitch.RemoveTask();
    }
}

__attribute__((naked, noipa)) void NFS_THISCALL RBTractor::SetHitchEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&RBTractor::SetHitchIncoming) : "memory");
}

void NFS_THISCALL RBTractor::PlaceObjectEntry(void* self, void* subject,
                                            const unsigned* transform) {
    RigidBody::PlaceObjectFromMotion(self, subject, transform);
    auto& tractor = *static_cast<volatile RBTractor*>(self);
    tractor.field_10c = 0;
    if (tractor.field_15c == nullptr) return;
    void* const member = Offset(self, 0x14c);
    Method<SwitchFn>(member, 8)(member, 1);
    Method<ActionFn>(member, 0x0c)(member);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069b100, nfs::car::RBTractor::SetHitchEntry);
NFS_DIAGNOSTIC_CODE(0x0069b100, nfs::car::RBTractor::SetHitchEntry);
NFS_BIND_CODE(0x006a77d0, nfs::car::RBTractor::PlaceObjectEntry);
NFS_DIAGNOSTIC_CODE(0x006a77d0, nfs::car::RBTractor::PlaceObjectEntry);
