#include "game/sim/cinematic_interfaces.h"

#include "core/hook.h"

namespace nfs::sim {
struct CinematicInterfaceEntries {
    static SequencerContextInterface* Initialize(void* storage, void* const volatile* registry) {
        void* const capturedRegistry = *registry;
        return SequencerContextInterface::Initialize(storage, capturedRegistry);
    }
    static CinematicInterface* DeleteCinematic(CinematicInterface* link,
                                              const volatile unsigned* flags) {
        return link->DeleteArgument(*flags);
    }
    static SequencerContextInterface* DeleteContext(SequencerContextInterface* link,
                                                    const volatile unsigned* flags) {
        return link->DeleteArgument(*flags);
    }
};
unsigned CinematicInterface_Key() { return CinematicInterface::Key(); }
unsigned SequencerContextInterface_Key() { return SequencerContextInterface::Key(); }
void* NFS_THISCALL CinematicInterface_Release(CinematicInterface* link) { return link->Release(); }
void* NFS_THISCALL SequencerContextInterface_Release(SequencerContextInterface* link) {
    return link->Release();
}
__attribute__((naked)) SequencerContextInterface* NFS_THISCALL
SequencerContextInterface_Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&CinematicInterfaceEntries::Initialize));
}
__attribute__((naked)) CinematicInterface* NFS_THISCALL CinematicInterface_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&CinematicInterfaceEntries::DeleteCinematic));
}
__attribute__((naked)) SequencerContextInterface* NFS_THISCALL
SequencerContextInterface_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&CinematicInterfaceEntries::DeleteContext));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x00445660, nfs::sim::CinematicInterface_Key);
NFS_DIAGNOSTIC_CODE(0x00445660, nfs::sim::CinematicInterface_Key);
NFS_BIND_CODE(0x00668440, nfs::sim::SequencerContextInterface_Key);
NFS_DIAGNOSTIC_CODE(0x00668440, nfs::sim::SequencerContextInterface_Key);
NFS_BIND_CODE(0x006edb70, nfs::sim::CinematicInterface_Release);
NFS_DIAGNOSTIC_CODE(0x006edb70, nfs::sim::CinematicInterface_Release);
NFS_BIND_CODE(0x00668450, nfs::sim::SequencerContextInterface_Release);
NFS_DIAGNOSTIC_CODE(0x00668450, nfs::sim::SequencerContextInterface_Release);
NFS_BIND_CODE(0x00668460, nfs::sim::SequencerContextInterface_Initialize);
NFS_DIAGNOSTIC_CODE(0x00668460, nfs::sim::SequencerContextInterface_Initialize);
NFS_BIND_CODE(0x006edbe0, nfs::sim::CinematicInterface_Delete);
NFS_DIAGNOSTIC_CODE(0x006edbe0, nfs::sim::CinematicInterface_Delete);
NFS_BIND_CODE(0x00668490, nfs::sim::SequencerContextInterface_Delete);
NFS_DIAGNOSTIC_CODE(0x00668490, nfs::sim::SequencerContextInterface_Delete);
