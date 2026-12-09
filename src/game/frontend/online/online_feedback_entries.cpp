#include "game/frontend/online/online_feedback_screen.h"
#include "core/hook.h"
namespace nfs::frontend::feedback_entries {
OnlineFeedbackScreen* InitializeBorrowed(OnlineFeedbackScreen* screen, volatile FeedbackWord* setup) {
    return screen->Initialize(*setup);
}
OnlineFeedbackScreen* DeleteBorrowed(OnlineFeedbackScreen* screen, volatile FeedbackWord* flags) {
    return screen->Delete(*flags);
}
unsigned NotifyBorrowed(OnlineFeedbackScreen* screen, volatile FeedbackMessage* packet) {
    return screen->Notify(*packet);
}
__attribute__((naked, noipa)) OnlineFeedbackScreen* NFS_THISCALL Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&InitializeBorrowed) : "memory");
}
void NFS_THISCALL Destroy(void* screen) { static_cast<OnlineFeedbackScreen*>(screen)->Destroy(); }
__attribute__((naked, noipa)) OnlineFeedbackScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL Notify(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $16" :: "i"(&NotifyBorrowed) : "memory");
}
__attribute__((naked, noipa)) OnlineFeedbackScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&OnlineFeedbackScreen::Create) : "memory");
}
void NFS_THISCALL Step(void* screen, int delta) { static_cast<OnlineFeedbackScreen*>(screen)->Step(delta); }
void NFS_THISCALL Submit(void* screen) { static_cast<OnlineFeedbackScreen*>(screen)->SubmitReport(); }
void NFS_THISCALL Settle(void* screen) { static_cast<OnlineFeedbackScreen*>(screen)->SettleSelection(); }
} // namespace nfs::frontend::feedback_entries
NFS_BIND_CODE(0x0054d530, nfs::frontend::feedback_entries::Initialize);
NFS_DIAGNOSTIC_CODE(0x0054d530, nfs::frontend::feedback_entries::Initialize);
NFS_BIND_CODE(0x005410d0, nfs::frontend::feedback_entries::Destroy);
NFS_DIAGNOSTIC_CODE(0x005410d0, nfs::frontend::feedback_entries::Destroy);
NFS_BIND_CODE(0x0054d6b0, nfs::frontend::feedback_entries::Delete);
NFS_DIAGNOSTIC_CODE(0x0054d6b0, nfs::frontend::feedback_entries::Delete);
NFS_BIND_CODE(0x00558290, nfs::frontend::feedback_entries::Create);
NFS_DIAGNOSTIC_CODE(0x00558290, nfs::frontend::feedback_entries::Create);
NFS_BIND_CODE(0x0055fef0, nfs::frontend::feedback_entries::Notify);
NFS_DIAGNOSTIC_CODE(0x0055fef0, nfs::frontend::feedback_entries::Notify);
NFS_BIND_CODE(0x00541140, nfs::frontend::feedback_entries::Step);
NFS_DIAGNOSTIC_CODE(0x00541140, nfs::frontend::feedback_entries::Step);
NFS_BIND_CODE(0x00541740, nfs::frontend::feedback_entries::Submit);
NFS_DIAGNOSTIC_CODE(0x00541740, nfs::frontend::feedback_entries::Submit);
NFS_BIND_CODE(0x005582f0, nfs::frontend::feedback_entries::Settle);
NFS_DIAGNOSTIC_CODE(0x005582f0, nfs::frontend::feedback_entries::Settle);
