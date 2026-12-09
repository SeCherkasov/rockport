#include "game/car/lifecycle/interface_deletion.h"
#include "game/car/effects/soundracer.h"
#include "game/car/effects/soundcar.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/hook.h"


namespace nfs::car {
namespace {
struct __attribute__((may_alias)) SoundCreationParameters {
    unsigned unk_00;
    void* volatile sourceOwner;
};
static_assert(offsetof(SoundCreationParameters, sourceOwner) == 4);

struct __attribute__((may_alias)) SoundCreationSourceTable {
    unsigned char unk_00[0x58];
    unsigned NFS_THISCALL (*QueryFlag)(void*);
};
static_assert(offsetof(SoundCreationSourceTable, QueryFlag) == 0x58);
struct __attribute__((may_alias)) SoundCreationSource {
    const SoundCreationSourceTable* volatile table;
};

void* CreationBindings(void* sourceOwner) {
    // Native6B4C47 selects address zero for a null owner, then reads +4
    // unconditionally. Keep that physical address calculation at this boundary.
    const unsigned ownerInterface = sourceOwner != nullptr
        ? reinterpret_cast<unsigned>(sourceOwner) + 0x2cu : 0u;
    return *reinterpret_cast<void* volatile*>(ownerInterface + 4u);
}

struct SoundRacerCreation {
    volatile unsigned* const originalWord;
    SoundCreationParameters* const parameters;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<SoundRacerCreation*>(payload);
        void* const sourceOwner = state.parameters->sourceOwner;
        void* const bindings = CreationBindings(sourceOwner);
        void* const source = stl::SortedFindValue8(bindings, CodeAddress(0x4040e0));
        if (source == nullptr) {
            return;
        }
        const auto* const table = static_cast<SoundCreationSource*>(source)->table;
        const unsigned flag = table->QueryFlag(source) != 0u ? 1u : 0u;
        void* const allocation = memory::FastMemAlloc(
            memory::kFastMem, sizeof(SoundRacer), nullptr);
        // Native6B4C7B publishes even null into the original first-formal cell.
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        state.allocationCredit = true;
        if (allocation != nullptr) {
            state.result = SoundRacer::ConstructEntry(
                allocation, state.parameters, reinterpret_cast<void*>(flag));
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<SoundRacerCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            // Native87D675 reloads the overwritten caller word during unwind.
            void* const allocation = reinterpret_cast<void*>(*state.originalWord);
            memory::FastMem::ReleaseBlock(allocation, sizeof(SoundRacer));
        }
    }
};
}  // namespace

void* SoundRacer::CreateIncoming(volatile unsigned* originalWord) {
    auto* const parameters = reinterpret_cast<SoundCreationParameters*>(*originalWord);
    SoundRacerCreation creation{originalWord, parameters};
    platform::RunWithRuntimeCleanup(&SoundRacerCreation::Build,
                                   &SoundRacerCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SoundRacer::CreateEntry(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SoundRacer::CreateIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL SoundRacer::DestroyEntry(void*) {
    asm volatile("jmp %P0" :: "i"(&SoundCar::DestroyEntry));
}
void* SoundRacer::DeleteIncoming(SoundRacer* racer,
                                const volatile unsigned char* originalFlags) {
    DestroyEntry(racer);
    // Native6B4BE8 reads the original first-formal BYTE after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && racer != nullptr) {
        memory::FastMemFree(memory::kFastMem, racer, sizeof(*racer), nullptr);
    }
    return racer;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundRacer::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SoundRacer::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b4c20, nfs::car::SoundRacer::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b4c20, nfs::car::SoundRacer::CreateEntry);
NFS_BIND_CODE(0x006b4c10, nfs::car::SoundRacer::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b4c10, nfs::car::SoundRacer::DestroyEntry);
NFS_BIND_CODE(0x006b4be0, nfs::car::SoundRacer::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b4be0, nfs::car::SoundRacer::DeleteEntry);

NFS_BIND_CODE(0x006b4bb0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundRacer, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006b4bb0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundRacer, 0x08u>);
NFS_BIND_CODE(0x006b4bc0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundRacer, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006b4bc0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundRacer, 0x4cu>);
NFS_BIND_CODE(0x006b4bd0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundRacer, 0x54u>);
NFS_DIAGNOSTIC_CODE(0x006b4bd0, nfs::car::DeleteFromBorrowedInterface<nfs::car::SoundRacer, 0x54u>);
