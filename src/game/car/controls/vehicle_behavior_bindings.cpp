#include "game/car/powertrain/enginedragster.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/vehicles/simplechopper.h"
#include "game/car/legacy/resetcar.h"

#include "core/hook.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

// Only this eight-byte prefix is observed by these three protocols.
struct __attribute__((may_alias)) BehaviorRegistryOwner {
    unsigned unknown0;
    void* volatile registry;
};
static_assert(offsetof(BehaviorRegistryOwner, registry) == 4);
static_assert(sizeof(BehaviorRegistryOwner) == 8);

bool MessageMatches(const void* message, const volatile Word* event) {
    unsigned identifier = *static_cast<const volatile Word*>(message);
    asm volatile("" : "+r"(identifier) :: "memory");
    const unsigned expected = *event;
    return identifier == expected;
}

void* FindBehaviorBinding(void* owner, unsigned selector) {
    auto* const source = static_cast<BehaviorRegistryOwner*>(owner);
    void* const registry = source->registry;
    return stl::SortedFindValue8(registry, CodeAddress(selector));
}
}  // namespace

// This helper receives a private copied word, never a borrowed original S4.
__attribute__((noipa, force_align_arg_pointer))
void EngineDragster::RefreshBehaviorBindingsOwned(
    EngineDragster* self, const void* heldMessage) {
    reinterpret_cast<EngineRacer*>(self)->RefreshBehaviorBindings(heldMessage);
    // The base may change the message contents and this owner's registry source.
    if (MessageMatches(heldMessage, reinterpret_cast<const volatile Word*>(
            NFS_AT_INT(bss_0092C658)))) {
        self->heatStatusEntry = FindBehaviorBinding(self->behaviorOwner, 0x404040);
    }
}

void EngineDragster::RefreshBehaviorBindings(const void* message) {
    RefreshBehaviorBindingsOwned(this, message);
    // Keep the owned packet as a real call frame rather than a sibling call.
    asm volatile("" ::: "memory");
}

__attribute__((naked, noipa)) void NFS_THISCALL EngineDragster::RefreshBehaviorBindingsEntry(
    void*, const void*) {
    // Copy the pointer once before any callback; the helper owns this word.
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&EngineDragster::RefreshBehaviorBindingsOwned) : "memory");
}

void SimpleChopper::RefreshPrimaryBindings() {
    binding4039f0 = FindBehaviorBinding(behaviorOwner, 0x4039f0);
    binding4039c0 = FindBehaviorBinding(behaviorOwner, 0x4039c0);
}

// This helper receives a private copied word, never a borrowed original S4.
__attribute__((noipa, force_align_arg_pointer))
void SimpleChopper::RefreshBehaviorBindingsOwned(
    SimpleChopper* self, const void* heldMessage) {
    if (MessageMatches(heldMessage, reinterpret_cast<const volatile Word*>(
            NFS_AT_INT(bss_0092C5E0)))) {
        self->RefreshPrimaryBindings();
    }
    // This is a second native test, including when the first branch ran.
    if (MessageMatches(heldMessage, reinterpret_cast<const volatile Word*>(
            NFS_AT_INT(bss_0092C618)))) {
        self->binding405000 = FindBehaviorBinding(self->behaviorOwner, 0x405000);
    }
}

void SimpleChopper::RefreshBehaviorBindings(const void* message) {
    RefreshBehaviorBindingsOwned(this, message);
    // Keep the owned packet as a real call frame rather than a sibling call.
    asm volatile("" ::: "memory");
}

__attribute__((naked, noipa)) void NFS_THISCALL SimpleChopper::RefreshBehaviorBindingsEntry(
    void*, const void*) {
    // Copy the pointer once before any callback; the helper owns this word.
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SimpleChopper::RefreshBehaviorBindingsOwned) : "memory");
}

void ResetCar::RefreshPrimaryBindings() {
    binding4039c0 = FindBehaviorBinding(behaviorOwner, 0x4039c0);
    binding4039e0 = FindBehaviorBinding(behaviorOwner, 0x4039e0);
}

// This helper receives a private copied word, never a borrowed original S4.
__attribute__((noipa, force_align_arg_pointer))
void ResetCar::RefreshBehaviorBindingsOwned(
    ResetCar* self, const void* heldMessage) {
    if (MessageMatches(heldMessage, reinterpret_cast<const volatile Word*>(
            NFS_AT_INT(bss_0092C658)))) {
        self->binding404040 = FindBehaviorBinding(self->behaviorOwner, 0x404040);
    }
    if (MessageMatches(heldMessage, reinterpret_cast<const volatile Word*>(
            NFS_AT_INT(bss_0092C5E0)))) {
        self->RefreshPrimaryBindings();
    }
}

void ResetCar::RefreshBehaviorBindings(const void* message) {
    RefreshBehaviorBindingsOwned(this, message);
    // Keep the owned packet as a real call frame rather than a sibling call.
    asm volatile("" ::: "memory");
}

__attribute__((naked, noipa)) void NFS_THISCALL ResetCar::RefreshBehaviorBindingsEntry(
    void*, const void*) {
    // Copy the pointer once before any callback; the helper owns this word.
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&ResetCar::RefreshBehaviorBindingsOwned) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a0bb0, nfs::car::EngineDragster::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x006a0bb0, nfs::car::EngineDragster::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x006a1fc0, nfs::car::SimpleChopper::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x006a1fc0, nfs::car::SimpleChopper::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x006a4480, nfs::car::ResetCar::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x006a4480, nfs::car::ResetCar::RefreshBehaviorBindingsEntry);
