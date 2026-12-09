#include "game/car/effects/effects_creation.h"

#include "core/hook.h"
#include "game/car/effects/car_effects.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

struct ClassTables {
    unsigned primary;
    unsigned secondary;
    unsigned listener;

    void Publish(void* object) const {
        auto* const words = static_cast<volatile Word*>(object);
        words[0] = primary;
        words[2] = secondary;
        words[0x48u / 4u] = listener;
    }
};

template<EffectsVariant Variant>
ClassTables Tables() {
    if constexpr (Variant == EffectsVariant::Sub_6A7E20) {
        return {NFS_AT(rdata_008AB408), NFS_AT(rdata_008AB3B8, 0x44u),
                NFS_AT(rdata_008AB3B8, 0x40u)};
    } else if constexpr (Variant == EffectsVariant::Car_6A8230) {
        return {NFS_AT(rdata_008AB4A8), NFS_AT(rdata_008AB458, 0x44u),
                NFS_AT(rdata_008AB458, 0x40u)};
    } else if constexpr (Variant == EffectsVariant::Sub_6A82F0) {
        return {NFS_AT(rdata_008AB4F8), NFS_AT(rdata_008AB4A8, 0x44u),
                NFS_AT(rdata_008AB4A8, 0x40u)};
    } else {
        return {NFS_AT(rdata_008AB548), NFS_AT(rdata_008AB4F8, 0x44u),
                NFS_AT(rdata_008AB4F8, 0x40u)};
    }
}

template<EffectsVariant Variant>
constexpr unsigned AllocationSize() {
    if constexpr (Variant == EffectsVariant::Car_6A8230) {
        return sizeof(CarEffects);
    } else {
        return sizeof(Effects);
    }
}
}  // namespace

template<EffectsVariant Variant>
struct EffectsCreation<Variant>::Allocation {
    const volatile unsigned* originalParameters;
    void* volatile allocation = nullptr;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Allocation*>(payload);
        void* const object = memory::FastMemAlloc(memory::kFastMem,
                                                AllocationSize<Variant>(), nullptr);
        state.allocation = object;
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        asm volatile("" ::: "memory");
        if (object != nullptr) {
            // The native factory reloads its actual S+4 word after allocation.
            void* const parameters = reinterpret_cast<void*>(*state.originalParameters);
            if constexpr (Variant == EffectsVariant::Car_6A8230) {
                CarEffects::ConstructEntry(object, parameters);
            } else {
                Effects::ConstructEntry(object, parameters);
            }
            Tables<Variant>().Publish(object);
        }
        state.result = object;
        state.allocationCredit = false;
    }

    static void Release(void* payload) {
        auto& state = *static_cast<Allocation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::FastMem::ReleaseBlock(state.allocation, AllocationSize<Variant>());
        }
    }
};

template<EffectsVariant Variant>
void* EffectsCreation<Variant>::CreateIncoming(const volatile unsigned* originalParameters) {
    Allocation state{originalParameters};
    platform::RunWithRuntimeCleanup(Allocation::Build, Allocation::Release, &state);
    return state.result;
}

template<EffectsVariant Variant>
__attribute__((naked, noipa)) void* EffectsCreation<Variant>::CreateEntry(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&EffectsCreation<Variant>::CreateIncoming) : "memory");
}

template<EffectsVariant Variant>
void* EffectsCreation<Variant>::DeleteIncoming(void* object,
                                              const volatile unsigned char* originalFlags) {
    Effects::DestroyEntry(object);
    if ((*originalFlags & 1u) != 0 && object != nullptr) {
        memory::FastMemFree(memory::kFastMem, object, AllocationSize<Variant>(), nullptr);
    }
    return object;
}

template<EffectsVariant Variant>
__attribute__((naked, noipa)) void* NFS_THISCALL EffectsCreation<Variant>::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&EffectsCreation<Variant>::DeleteIncoming) : "memory");
}

template<EffectsVariant Variant>
__attribute__((naked, noipa)) void* NFS_THISCALL EffectsCreation<Variant>::DeleteInterfaceEntry(void*, unsigned) {
    asm volatile("sub $8,%%ecx\n\tjmp %P0"
                 :: "i"(&EffectsCreation<Variant>::DeleteEntry) : "memory");
}

using Effects6A7E20 = EffectsCreation<EffectsVariant::Sub_6A7E20>;
using CarEffects6A8230 = EffectsCreation<EffectsVariant::Car_6A8230>;
using Effects6A82F0 = EffectsCreation<EffectsVariant::Sub_6A82F0>;
using Effects6A84F0 = EffectsCreation<EffectsVariant::Sub_6A84F0>;

}  // namespace nfs::car
NFS_BIND_CODE(0x006a7e20, nfs::car::Effects6A7E20::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006a7e20, nfs::car::Effects6A7E20::CreateEntry);
NFS_BIND_CODE(0x006a8230, nfs::car::CarEffects6A8230::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006a8230, nfs::car::CarEffects6A8230::CreateEntry);
NFS_BIND_CODE(0x006a82f0, nfs::car::Effects6A82F0::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006a82f0, nfs::car::Effects6A82F0::CreateEntry);
NFS_BIND_CODE(0x006a84f0, nfs::car::Effects6A84F0::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006a84f0, nfs::car::Effects6A84F0::CreateEntry);
NFS_BIND_CODE(0x006a7ea0, nfs::car::Effects6A7E20::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006a7ea0, nfs::car::Effects6A7E20::DeleteEntry);
NFS_BIND_CODE(0x006a82b0, nfs::car::CarEffects6A8230::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006a82b0, nfs::car::CarEffects6A8230::DeleteEntry);
NFS_BIND_CODE(0x006a8370, nfs::car::Effects6A82F0::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006a8370, nfs::car::Effects6A82F0::DeleteEntry);
NFS_BIND_CODE(0x006a8570, nfs::car::Effects6A84F0::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006a8570, nfs::car::Effects6A84F0::DeleteEntry);
NFS_BIND_CODE(0x0069bd60, nfs::car::Effects6A7E20::DeleteInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x0069bd60, nfs::car::Effects6A7E20::DeleteInterfaceEntry);
NFS_BIND_CODE(0x0069be90, nfs::car::CarEffects6A8230::DeleteInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x0069be90, nfs::car::CarEffects6A8230::DeleteInterfaceEntry);
NFS_BIND_CODE(0x0069bed0, nfs::car::Effects6A82F0::DeleteInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x0069bed0, nfs::car::Effects6A82F0::DeleteInterfaceEntry);
NFS_BIND_CODE(0x0069bf10, nfs::car::Effects6A84F0::DeleteInterfaceEntry);
NFS_DIAGNOSTIC_CODE(0x0069bf10, nfs::car::Effects6A84F0::DeleteInterfaceEntry);
