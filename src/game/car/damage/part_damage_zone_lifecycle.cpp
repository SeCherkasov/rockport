#include "game/car/original_data/car_resource_slots.h"
#include "game/car/damage/vehiclepartdamagezone.h"

#include "core/hook.h"
#include "game/containers/vector_storage.h"
#include "game/containers/word_vector.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "platform/runtime_cleanup.h"
#include "game/world/original_data/objects.h"
#include <bit>

// These existing instantiations implement the zone's native vector entries.
namespace nfs::stl {
struct Res_75df10;
struct Push_75ecb0;
template<class Policy> void NFS_THISCALL Reserve(Vector*, unsigned);
template<class Policy> void NFS_THISCALL PushBack(Vector*, const unsigned*);
}  // namespace nfs::stl

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
}  // namespace

struct VehiclePartDamageZone::Lifetime {
    VehiclePartDamageZone* const owner;
    volatile unsigned* const arguments;
    volatile unsigned* const frame;

    static void Construct(void*) __attribute__((noipa));
    static void Destroy(void*) __attribute__((noipa));
    static void Unwind(void*) __attribute__((noipa));
    static void ReserveArmed(Lifetime*) __attribute__((naked, noipa));
};

void VehiclePartDamageZone::ClearStorage() {
    auto& self = *static_cast<volatile VehiclePartDamageZone*>(this);
    self.field_c = nullptr;
    self.field_10 = nullptr;
    self.field_14 = nullptr;
}

void VehiclePartDamageZone::Lifetime::ReserveArmed(Lifetime*) {
    static_assert(offsetof(Lifetime, owner) == 0);
    static_assert(offsetof(Lifetime, frame) == 8);
    // The count is pending on the callee's stack before credit zero is armed.
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "and $-16,%%esp\n\tsub $12,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
                 "mov (%%eax),%%ecx\n\tadd $8,%%ecx\n\tmov 8(%%eax),%%edx\n\t"
                 "push $20\n\tmovl $0,12(%%edx)\n\tcall %P[reserve]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
                 ".cfi_def_cfa 4,4\n\tret"
        : : [reserve] "i"(&stl::Reserve<stl::Res_75df10>) : "memory");
}

void VehiclePartDamageZone::Lifetime::Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& self = *static_cast<volatile VehiclePartDamageZone*>(state.owner);
    // Read true S4 before any owner store: it may alias the owner prefix.
    const unsigned index = state.arguments[0];
    self.field_0 = std::bit_cast<int>(index);
    self.field_4 = 0;
    state.frame[0] = Address(state.owner);  // Native saved self at original E-16.
    state.owner->ClearStorage();
    ReserveArmed(&state);

    // Reserve may replace true S8. Each matching value reuses true S4.
    unsigned cursor = state.arguments[1];
    if (cursor != 0) {
        unsigned key;
        do {
            key = Read(cursor);
            if (key == static_cast<unsigned>(self.field_0)) {
                state.arguments[0] = Read(cursor + 4u);
                stl::PushBack<stl::Push_75ecb0>(
                    reinterpret_cast<stl::Vector*>(Address(state.owner) + 8u),
                    const_cast<const unsigned*>(state.arguments));
            }
            cursor += 8u;
        } while (key != 0xffffu);
    }
    // RuntimeCleanup also invokes Unwind after a normal operation.
    state.frame[3] = ~0u;
}

void VehiclePartDamageZone::Lifetime::Destroy(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& self = *static_cast<volatile VehiclePartDamageZone*>(state.owner);
    state.frame[0] = Address(state.owner);
    unsigned* const begin = self.field_c;
    state.frame[3] = 0;  // Native reads begin before arming the member cleanup.
    if (begin != nullptr) {
        // SUB/SAR2/SHL2 is this mask on the wrapped 32-bit difference.
        const unsigned bytes = (Address(self.field_14) - Address(begin)) & ~3u;
        memory::FastMemFree(memory::kFastMem, begin, bytes, nullptr);
    }
    state.owner->ClearStorage();
    state.frame[3] = ~0u;
    // Native compares its fixed zero EAX with zero, so the second free is
    // unreachable. Its second three stores are still observable.
    state.owner->ClearStorage();
}

void VehiclePartDamageZone::Lifetime::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.frame[3] != 0) return;
    state.frame[3] = ~0u;
    // Both native maps read the actual saved-self home, not the held owner.
    const unsigned savedOwner = state.frame[0];
    reinterpret_cast<containers::VectorStorage*>(savedOwner + 0xcu)->Release(2, nullptr);
}

VehiclePartDamageZone* VehiclePartDamageZone::ConstructIncoming(
        VehiclePartDamageZone* owner, volatile unsigned* arguments,
        volatile unsigned* frame) {
    Lifetime state{owner, arguments, frame};
    platform::RunWithRuntimeCleanup(Lifetime::Construct, Lifetime::Unwind, &state);
    return owner;
}
unsigned VehiclePartDamageZone::DestroyIncoming(VehiclePartDamageZone* owner,
        volatile unsigned* frame) {
    Lifetime state{owner, nullptr, frame};
    platform::RunWithRuntimeCleanup(Lifetime::Destroy, Lifetime::Unwind, &state);
    return 0;
}

VehiclePartDamageZone* NFS_THISCALL VehiclePartDamageZone::ConstructEntry(
        VehiclePartDamageZone*, unsigned, const void*) {
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "movl $-1,12(%%esp)\n\tmov %%esp,%%edx\n\tlea 20(%%esp),%%eax\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $28,%%esp\n\t.cfi_adjust_cfa_offset -28\n\tret $8"
        : : [body] "i"(&ConstructIncoming) : "memory");
}
unsigned NFS_THISCALL VehiclePartDamageZone::DestroyEntry(VehiclePartDamageZone*) {
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "movl $-1,12(%%esp)\n\tmov %%esp,%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $24,%%esp\n\t.cfi_adjust_cfa_offset -24\n\tret"
        : : [body] "i"(&DestroyIncoming) : "memory");
}

VehiclePartDamageZone* VehiclePartDamageZone::DeleteIncoming(
        VehiclePartDamageZone* owner, const volatile unsigned char* flags) {
    DestroyEntry(owner);
    if ((*flags & 1u) != 0) {
        auto* const pool = reinterpret_cast<memory::ObjPool*>(
            Read(NFS_AT_INT(vehicleDamageZonePoolStorage)));
        memory::ObjPool::ReleaseObjectTo(pool, owner);
    }
    return owner;
}
VehiclePartDamageZone* NFS_THISCALL VehiclePartDamageZone::DeleteEntry(
        VehiclePartDamageZone*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0075eee0, nfs::car::VehiclePartDamageZone::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0075eee0, nfs::car::VehiclePartDamageZone::ConstructEntry);
NFS_BIND_CODE(0x0075a8e0, nfs::car::VehiclePartDamageZone::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0075a8e0, nfs::car::VehiclePartDamageZone::DestroyEntry);
NFS_BIND_CODE(0x0075c300, nfs::car::VehiclePartDamageZone::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0075c300, nfs::car::VehiclePartDamageZone::DeleteEntry);
