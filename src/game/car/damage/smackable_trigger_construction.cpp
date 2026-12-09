#include "game/car/damage/smackabletrigger.h"
#include "game/world/collision/collision_world_publication.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "game/world/collision/wcollisionassets.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
void NFS_THISCALL InitFromCopyAndRelink_782f10(void*, const void*, const float*);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
using BuildTriggerBody = void* NFS_THISCALL(void*, const float*, const float*, void*, unsigned);
using Quaternion = void(const float*, float*);
}  // namespace

struct SmackableTrigger::Construction {
    SmackableTrigger* self;
    volatile unsigned* arguments;
    volatile int credit = -1;

    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        SmackableTrigger* const self = state.self;
        // S14 is held before either allocation, then becomes the unwind home.
        const unsigned flags = state.arguments[4] | 0x40143u;
        void* const shape = memory::FastMemAlloc(
            memory::kFastMem, 0x48u,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A93DC)));
        void* const allocation = memory::FastMemAlloc(memory::kFastMem, 0x40u, nullptr);
        state.arguments[4] = Address(allocation);
        const unsigned matrix = state.arguments[2];
        state.credit = 0;
        void* trigger = nullptr;
        if (allocation != nullptr) {
            const unsigned extent = state.arguments[3];
            trigger = CodeAt<BuildTriggerBody>(0x007701d0u)(
                allocation, reinterpret_cast<const float*>(matrix),
                reinterpret_cast<const float*>(extent), shape, flags);
        }
        Write(Address(self), Address(trigger));
        Write(Address(shape), 1u);
        Write(Address(self) + 4u, Address(shape) + 0x20u);
        Write(Address(shape) + 0x18u, 0x10u);
        Write(Address(shape) + 0x10u, 0xeb626f77u);
        Write(Address(shape) + 0x1cu, 0u);
        Write(Address(shape) + 0x14u, 0x38u);

        const unsigned registered = Read(Address(self));
        // The native entry reads this manager although accepted AddTrigger
        // ignores its incoming ECX. Keep the read before disarming state 0.
        static_cast<void>(::nfs::world::VolatileCollisionWorld().root);
        state.credit = -1;
        world::WCollisionAssets::AddTrigger(static_cast<world::WTrigger*>(Pointer(registered)));
        const unsigned char flag = *reinterpret_cast<const volatile unsigned char*>(
            state.arguments + 1);
        if (flag == 0u) {
            const unsigned extent = state.arguments[3];
            const unsigned current = Read(Address(self));
            world::InitFromCopyAndRelink_782f10(
                Pointer(current), Pointer(matrix), reinterpret_cast<const float*>(extent));
        }
        const unsigned valueRecord = Read(Address(self) + 4u);
        const unsigned value = state.arguments[0];
        Write(valueRecord + 0x10u, value);
        const unsigned flagRecord = Read(Address(self) + 4u);
        const unsigned char freshFlag = *reinterpret_cast<const volatile unsigned char*>(
            state.arguments + 1);
        *reinterpret_cast<volatile unsigned char*>(flagRecord + 0x24u) = freshFlag;
        const unsigned quaternion = Read(Address(self) + 4u) + 0x14u;
        CodeAt<Quaternion>(0x005d06a0u)(reinterpret_cast<const float*>(matrix),
                                       reinterpret_cast<float*>(quaternion));
        const unsigned place = Read(Address(self) + 4u) + 4u;
        const unsigned x = Read(matrix + 0x30u);
        Write(place, x);
        const unsigned y = Read(matrix + 0x34u);
        Write(place + 4u, y);
        const unsigned z = Read(matrix + 0x38u);
        Write(place + 8u, z);
        const unsigned current = Read(Address(self));
        const unsigned triggerFlags = Read(current + 0x10u);
        Write(current + 0x10u, triggerFlags | 0x100u);
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (state.credit == 0) {
            state.credit = -1;
            // Own map8DD8E0/action87A450 reads true original S14 late.
            memory::FastMem::ReleaseBlock(Pointer(state.arguments[4]), 0x40u);
        }
    }
};

SmackableTrigger* SmackableTrigger::ConstructIncoming(
    SmackableTrigger* self, volatile unsigned* arguments) {
    Construction state{Opaque(self), arguments};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return self;
}
SmackableTrigger* SmackableTrigger::Construct(SmackableTrigger* self, unsigned value,
    unsigned flag, const float* matrix, const float* extent, unsigned flags) {
    volatile unsigned arguments[5]{value, flag, Address(matrix), Address(extent), flags};
    return ConstructIncoming(self, arguments);
}
SmackableTrigger* NFS_THISCALL SmackableTrigger::ConstructEntry(
    SmackableTrigger*, unsigned, unsigned, const float*, const float*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
                 : : [body] "i"(&ConstructIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00667e70, nfs::car::SmackableTrigger::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00667e70, nfs::car::SmackableTrigger::ConstructEntry);
