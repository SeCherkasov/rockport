#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/attrib/legacy/behavior.h"

#include <bit>
#include "core/hook.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/sim/object.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
void* NFS_THISCALL Sim_Object_Destruct(void*);
}

namespace nfs::attrib {
namespace {
using Word = unsigned __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

template<class T>
T Read(const void* storage, unsigned offset = 0) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(storage) + offset);
}
void WriteWord(unsigned& destination, unsigned value) {
    *reinterpret_cast<volatile Word*>(&destination) = value;
}
}  // namespace

struct Behavior::Construction {
    Behavior* behavior;
    volatile unsigned* arguments;
    unsigned kind;
    volatile bool baseConstructed = false;

    void PublishDescription(void* description) {
        WriteWord(behavior->field_0, NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset));
        WriteWord(behavior->field_8, NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset));
        *reinterpret_cast<volatile unsigned char*>(&behavior->field_2d) = 0;
        behavior->sourceOwner = Read<Pointer>(description, 4);
        void* owner = Read<Pointer>(description, 4);
        asm volatile("" : "+r"(owner) : : "memory");
        baseConstructed = true;
        behavior->sourceInterface = owner != nullptr
            ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + 0x2cu) : nullptr;
        void* const matchingWord = Read<Pointer>(description, 0xc);
        behavior->matchingValue = Read<Word>(matchingWord);
        void* const descriptionWord = Read<Pointer>(description, 8);
        behavior->descriptionValue = Read<Word>(descriptionWord);
        behavior->matchedIndex = 0;
        WriteWord(behavior->field_44, 0);
    }
    void FindMatchingValue(void* description) {
        void* const owner = Read<Pointer>(description, 4);
        void* const interface = reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + 0x2cu);
        const unsigned table = Read<Word>(interface);
        using Query = CollectionHandle* NFS_THISCALL(void*);
        Query* const query = Read<Query*>(reinterpret_cast<void*>(table), 0x44);
        CollectionHandle* const handle = query(interface);
        const unsigned count = ValueCount<0x104e9d16u>(handle);
        if (behavior->matchedIndex >= count) return;
        do {
            const unsigned index = behavior->matchedIndex;
            void* value = handle->ValuePointer(0x104e9d16u, std::bit_cast<int>(index));
            if (value == nullptr) value = DefaultValuePtr(16);
            unsigned candidate = Read<Word>(value, 8);
            asm volatile("" : "+r"(candidate) : : "memory");
            if (candidate == behavior->matchingValue) return;
            const unsigned next = behavior->matchedIndex + 1u;
            behavior->matchedIndex = next;
            if (next >= count) return;
        } while (true);
    }
    static void Build(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        sim::SimObject::Initialize(state.behavior, state.kind + 1u);
        // Native observes S+4 after the Sim base call, before publishing tables.
        void* description = reinterpret_cast<void*>(state.arguments[0]);
        asm volatile("" : "+r"(description) : : "memory");
        state.PublishDescription(description);
        state.FindMatchingValue(description);
        state.baseConstructed = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (state.baseConstructed) {
            state.baseConstructed = false;
            sim::Sim_Object_Destruct(state.behavior);
        }
    }
};

void* Behavior::ConstructIncoming(void* storage, volatile unsigned* arguments) {
    const unsigned kind = arguments[1];
    auto* const behavior = static_cast<Behavior*>(storage);
    Construction state{behavior, arguments, kind};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::Release, &state);
    return behavior;
}
__attribute__((naked, noipa)) void* NFS_THISCALL Behavior::ConstructEntry(
    void*, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&Behavior::ConstructIncoming) : "memory");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x006717f0, nfs::attrib::Behavior::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006717f0, nfs::attrib::Behavior::ConstructEntry);
NFS_BIND_CODE(0x00410500, nfs::attrib::Behavior::ReleaseBaseEntry);
NFS_DIAGNOSTIC_CODE(0x00410500, nfs::attrib::Behavior::ReleaseBaseEntry);

namespace nfs::attrib {

// The derived behavior tables share this lookup result.
unsigned NFS_THISCALL ReadBehaviorMatchedIndex(const Behavior* behavior) {
    return behavior->matchedIndex;
}

__attribute__((naked, noipa)) void NFS_THISCALL
OnBehaviorOwnerAttached(Behavior*, unsigned) { asm volatile("ret $4"); }

__attribute__((naked, noipa)) void NFS_THISCALL
OnBehaviorOwnerDetached(Behavior*, unsigned) { asm volatile("ret $4"); }

__attribute__((naked, noipa)) void NFS_THISCALL
OnBehaviorChange(Behavior*, unsigned) { asm volatile("ret $4"); }

__attribute__((naked, noipa)) void NFS_THISCALL
OnBehaviorTaskSimulate(Behavior*, unsigned) { asm volatile("ret $4"); }

__attribute__((naked, noipa)) void NFS_THISCALL
OnBehaviorPause(Behavior*) { asm volatile("ret"); }

__attribute__((naked, noipa)) void NFS_THISCALL
OnBehaviorUnpause(Behavior*) { asm volatile("ret"); }
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00403bf0, nfs::attrib::OnBehaviorOwnerAttached);
NFS_DIAGNOSTIC_CODE(0x00403bf0, nfs::attrib::OnBehaviorOwnerAttached);
NFS_BIND_CODE(0x00403c00, nfs::attrib::OnBehaviorOwnerDetached);
NFS_DIAGNOSTIC_CODE(0x00403c00, nfs::attrib::OnBehaviorOwnerDetached);
NFS_BIND_CODE(0x00403c20, nfs::attrib::OnBehaviorChange);
NFS_DIAGNOSTIC_CODE(0x00403c20, nfs::attrib::OnBehaviorChange);
NFS_BIND_CODE(0x00410530, nfs::attrib::OnBehaviorTaskSimulate);
NFS_DIAGNOSTIC_CODE(0x00410530, nfs::attrib::OnBehaviorTaskSimulate);
NFS_BIND_CODE(0x00410540, nfs::attrib::OnBehaviorPause);
NFS_DIAGNOSTIC_CODE(0x00410540, nfs::attrib::OnBehaviorPause);
NFS_BIND_CODE(0x00410550, nfs::attrib::OnBehaviorUnpause);
NFS_DIAGNOSTIC_CODE(0x00410550, nfs::attrib::OnBehaviorUnpause);

NFS_BIND_CODE(0x00410520, nfs::attrib::ReadBehaviorMatchedIndex);
NFS_DIAGNOSTIC_CODE(0x00410520, nfs::attrib::ReadBehaviorMatchedIndex);
