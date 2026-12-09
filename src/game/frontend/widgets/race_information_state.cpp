#include "core/hook.h"
#include "game/frontend/widgets/race_information.h"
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
typedef int SignedWord __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
}
void RaceInformation::SetNumberOfRacers(unsigned value) { At<Word>(this, 0x38) = value; }
void RaceInformation::SetNumberOfLaps(unsigned value) { At<Word>(this, 0x3c) = value; }
void RaceInformation::SetPlayerPosition(unsigned value) { At<Word>(this, 0x40) = value; }
void RaceInformation::SetPlayerLapNumber(const volatile int& value) {
    const int limit = At<SignedWord>(this, 0x3c);
    const int incoming = value;
    At<SignedWord>(this, 0x44) = incoming > limit ? limit : incoming;
}
void RaceInformation::SetPlayerLapTime(unsigned bits) { At<Word>(this, 0x48) = bits; }
void RaceInformation::SetSuddenDeathMode(unsigned char value) { At<unsigned char>(this, 0x4c) = value; }
void RaceInformation::SetPlayerPercentComplete(unsigned bits) { At<Word>(this, 0x50) = bits; }
void RaceInformation::SetPlayerTollboothsCrossed(unsigned value) { At<Word>(this, 0x54) = value; }
void RaceInformation::SetNumberOfTollbooths(unsigned value) { At<Word>(this, 0x58) = value; }

struct RaceInformation::Destruction { RaceInformation* self; volatile bool parentArmed; };
void RaceInformation::UnwindDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.parentArmed) {
        work.parentArmed = false;
        DrainPooledList_59c930(work.self);
    }
}
void RaceInformation::DestroyArt(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    RaceInformation* const self = work.self;
    ObserverPrefix* const observer = &self->observer;
    auto* const observerFields = static_cast<volatile ObserverPrefix*>(observer);
    At<Word>(self, 0) = NFS_AT(rdata_008A22CC, 0x28);
    observerFields->table = NFS_AT(rdata_008A22CC);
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
void RaceInformation::Destroy() {
    Destruction work{this, false};
    platform::RunWithRuntimeCleanup(DestroyArt, UnwindDestruction, &work);
}
RaceInformation* RaceInformation::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
}

namespace nfs::frontend {
namespace {
// The raw setters borrow S4 and preserve entry ECX, as the native leaves do.
// In particular, the byte setter never rewrites or widens the caller's S4.
template<class T> const volatile T& Argument(const volatile unsigned* argument) {
    return *reinterpret_cast<const volatile T*>(argument);
}
void __attribute__((noipa, force_align_arg_pointer))
NumberOfRacersBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetNumberOfRacers(Argument<unsigned>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
NumberOfLapsBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetNumberOfLaps(Argument<unsigned>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
PlayerPositionBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetPlayerPosition(Argument<unsigned>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
PlayerLapNumberBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetPlayerLapNumber(Argument<int>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
PlayerLapTimeBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetPlayerLapTime(Argument<unsigned>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
SuddenDeathModeBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetSuddenDeathMode(Argument<unsigned char>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
PlayerPercentCompleteBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetPlayerPercentComplete(Argument<unsigned>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
PlayerTollboothsCrossedBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetPlayerTollboothsCrossed(Argument<unsigned>(argument));
}
void __attribute__((noipa, force_align_arg_pointer))
NumberOfTollboothsBody(RaceInformation* self, const volatile unsigned* argument) {
    self->SetNumberOfTollbooths(Argument<unsigned>(argument));
}

}

#define RACE_INFORMATION_SETTER(Name) \
void NFS_THISCALL __attribute__((naked, noipa)) RaceInformation::Set##Name##Storage(ObserverPrefix*, unsigned) { \
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 ".cfi_offset 1, -8\n\tleal 8(%%esp), %%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tleal -48(%%ecx), %%eax\n\t" \
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4" \
                 : : "i"(&Name##Body) : "eax", "memory"); \
}
RACE_INFORMATION_SETTER(NumberOfRacers)
RACE_INFORMATION_SETTER(NumberOfLaps)
RACE_INFORMATION_SETTER(PlayerPosition)
RACE_INFORMATION_SETTER(PlayerLapNumber)
RACE_INFORMATION_SETTER(PlayerLapTime)
RACE_INFORMATION_SETTER(SuddenDeathMode)
RACE_INFORMATION_SETTER(PlayerPercentComplete)
RACE_INFORMATION_SETTER(PlayerTollboothsCrossed)
RACE_INFORMATION_SETTER(NumberOfTollbooths)
#undef RACE_INFORMATION_SETTER

namespace {
RaceInformation* __attribute__((noipa, force_align_arg_pointer))
DeleteBody(RaceInformation* self, const volatile unsigned* flags) { return self->Delete(*flags); }
}
RaceInformation* NFS_THISCALL __attribute__((naked, noipa)) RaceInformation::DeleteStorage(RaceInformation*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DeleteBody) : "eax", "memory");
}
RaceInformation* NFS_THISCALL __attribute__((naked, noipa)) RaceInformation::DeleteObserverStorage(ObserverPrefix*, unsigned) {
    asm volatile("subl $48, %%ecx\n\tjmp %c0" : : "i"(&RaceInformation::DeleteStorage) : "ecx", "memory");
}
void NFS_THISCALL RaceInformation::DestroyStorage(RaceInformation* self) { self->Destroy(); }
}

NFS_BIND_CODE(0x0059ef80, nfs::frontend::RaceInformation::SetNumberOfRacersStorage);
NFS_DIAGNOSTIC_CODE(0x0059ef80, nfs::frontend::RaceInformation::SetNumberOfRacersStorage);

NFS_BIND_CODE(0x0059ef90, nfs::frontend::RaceInformation::SetNumberOfLapsStorage);
NFS_DIAGNOSTIC_CODE(0x0059ef90, nfs::frontend::RaceInformation::SetNumberOfLapsStorage);

NFS_BIND_CODE(0x0059efa0, nfs::frontend::RaceInformation::SetPlayerPositionStorage);
NFS_DIAGNOSTIC_CODE(0x0059efa0, nfs::frontend::RaceInformation::SetPlayerPositionStorage);

NFS_BIND_CODE(0x0059efb0, nfs::frontend::RaceInformation::SetPlayerLapNumberStorage);
NFS_DIAGNOSTIC_CODE(0x0059efb0, nfs::frontend::RaceInformation::SetPlayerLapNumberStorage);

NFS_BIND_CODE(0x0059efd0, nfs::frontend::RaceInformation::SetPlayerLapTimeStorage);
NFS_DIAGNOSTIC_CODE(0x0059efd0, nfs::frontend::RaceInformation::SetPlayerLapTimeStorage);

NFS_BIND_CODE(0x0059efe0, nfs::frontend::RaceInformation::SetSuddenDeathModeStorage);
NFS_DIAGNOSTIC_CODE(0x0059efe0, nfs::frontend::RaceInformation::SetSuddenDeathModeStorage);

NFS_BIND_CODE(0x0059eff0, nfs::frontend::RaceInformation::SetPlayerPercentCompleteStorage);
NFS_DIAGNOSTIC_CODE(0x0059eff0, nfs::frontend::RaceInformation::SetPlayerPercentCompleteStorage);

NFS_BIND_CODE(0x0059f000, nfs::frontend::RaceInformation::SetPlayerTollboothsCrossedStorage);
NFS_DIAGNOSTIC_CODE(0x0059f000, nfs::frontend::RaceInformation::SetPlayerTollboothsCrossedStorage);

NFS_BIND_CODE(0x0059f010, nfs::frontend::RaceInformation::SetNumberOfTollboothsStorage);
NFS_DIAGNOSTIC_CODE(0x0059f010, nfs::frontend::RaceInformation::SetNumberOfTollboothsStorage);

NFS_BIND_CODE(0x0059f020, nfs::frontend::RaceInformation::DeleteObserverStorage);
NFS_DIAGNOSTIC_CODE(0x0059f020, nfs::frontend::RaceInformation::DeleteObserverStorage);

NFS_BIND_CODE(0x0059f030, nfs::frontend::RaceInformation::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0059f030, nfs::frontend::RaceInformation::DeleteStorage);

NFS_BIND_CODE(0x0059f050, nfs::frontend::RaceInformation::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0059f050, nfs::frontend::RaceInformation::DestroyStorage);
