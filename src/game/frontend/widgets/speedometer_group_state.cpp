#include "core/hook.h"
#include "game/frontend/widgets/speedometer_group.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL DrainPooledList_59c930(void*);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
}
unsigned SpeedometerGroup::SetSpeed(unsigned bits) {
    static_cast<volatile SpeedometerGroup*>(this)->speedBits = bits;
    return bits;
}

struct SpeedometerGroup::Destruction { SpeedometerGroup* self; volatile bool parentArmed; };
void SpeedometerGroup::UnwindDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.parentArmed) {
        work.parentArmed = false;
        DrainPooledList_59c930(work.self);
    }
}
void SpeedometerGroup::DestroyArt(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    SpeedometerGroup* const self = work.self;
    ObserverPrefix* const observer = &self->observer;
    auto* const observerFields = static_cast<volatile ObserverPrefix*>(observer);
    At<Word>(self, 0) = NFS_AT(rdata_008A21CC, 8);
    observerFields->table = NFS_AT(rdata_008A21CC);
    void* const registry = observerFields->registry;
    work.parentArmed = true;
    observerFields->table = NFS_AT(sharedUnitAndBaseInterface, 4);
    static_cast<sim::InterfaceRegistry*>(registry)->Remove(observer);
    At<Word>(self, 0) = NFS_AT(rdata_008A1E80);
    void* node = At<Pointer>(self, 8);
    void* const head = Offset(self, 8);
    work.parentArmed = false;
    while (node != head) {
        void* const next = At<Pointer>(node, 0);
        void* const previous = At<Pointer>(node, 4);
        At<Pointer>(previous, 0) = next;
        At<Pointer>(next, 4) = previous;
        memory::PooledListNodes::Release(node);
        node = At<Pointer>(head, 0);
    }
}
void SpeedometerGroup::Destroy() {
    Destruction work{this, false};
    platform::RunWithRuntimeCleanup(DestroyArt, UnwindDestruction, &work);
}
SpeedometerGroup* SpeedometerGroup::DeleteBorrowed(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

SpeedometerGroup* SpeedometerGroup::Delete(unsigned flags) {
    return DeleteBorrowed(flags);
}

unsigned __attribute__((noipa, force_align_arg_pointer))
SpeedometerGroup::SetSpeedBody(SpeedometerGroup* self, const volatile unsigned* value) {
    return self->SetSpeed(*value);
}
// Preserve entry ECX and raw EAX, borrowing the original S4 bits.
unsigned NFS_THISCALL __attribute__((naked, noipa)) SpeedometerGroup::SetSpeedStorage(ObserverPrefix*, unsigned) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -8\n\t"
                 "leal 8(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "leal -48(%%ecx), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 : : "i"(&SpeedometerGroup::SetSpeedBody) : "eax", "memory");
}
void NFS_THISCALL SpeedometerGroup::DestroyStorage(SpeedometerGroup* self) { self->Destroy(); }
SpeedometerGroup* __attribute__((noipa, force_align_arg_pointer))
SpeedometerGroup::DeleteBody(SpeedometerGroup* self, const volatile unsigned* flags) { return self->DeleteBorrowed(*flags); }
SpeedometerGroup* NFS_THISCALL __attribute__((naked, noipa)) SpeedometerGroup::DeleteStorage(SpeedometerGroup*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&SpeedometerGroup::DeleteBody) : "eax", "memory");
}
SpeedometerGroup* NFS_THISCALL __attribute__((naked, noipa)) SpeedometerGroup::DeleteObserverStorage(ObserverPrefix*, unsigned) {
    asm volatile("subl $48, %%ecx\n\tjmp %c0" : : "i"(&SpeedometerGroup::DeleteStorage) : "ecx", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059e900, nfs::frontend::SpeedometerGroup::SetSpeedStorage);
NFS_DIAGNOSTIC_CODE(0x0059e900, nfs::frontend::SpeedometerGroup::SetSpeedStorage);
NFS_BIND_CODE(0x0059e910, nfs::frontend::SpeedometerGroup::DeleteObserverStorage);
NFS_DIAGNOSTIC_CODE(0x0059e910, nfs::frontend::SpeedometerGroup::DeleteObserverStorage);
NFS_BIND_CODE(0x0059e920, nfs::frontend::SpeedometerGroup::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0059e920, nfs::frontend::SpeedometerGroup::DeleteStorage);
NFS_BIND_CODE(0x0059e940, nfs::frontend::SpeedometerGroup::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0059e940, nfs::frontend::SpeedometerGroup::DestroyStorage);
