#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/messages/sms_mailbox_detail.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
__attribute__((noipa)) SmsMailboxScreen* NFS_THISCALL InitializeMailbox(
    SmsMailboxScreen* screen, unsigned setup) {
    return screen->Initialize(setup);
}
void NFS_THISCALL DestroyMailbox(SmsMailboxScreen* screen) {
    screen->Destroy();
}
__attribute__((noipa)) SmsMailboxScreen* NFS_THISCALL DeleteMailbox(
    SmsMailboxScreen* screen, unsigned flags) {
    return screen->Delete(flags);
}
__attribute__((noipa)) SmsMailboxScreen* NFS_THISCALL DeleteMailboxList(
    void* list, unsigned flags) {
    auto* const screen = reinterpret_cast<SmsMailboxScreen*>(static_cast<unsigned char*>(list) - 0x2c);
    return screen->Delete(flags);
}
__attribute__((noipa)) SmsMailboxScreen* CreateMailbox(void* setup) {
    return SmsMailboxScreen::Create(setup);
}
__attribute__((noipa)) void NFS_THISCALL AddMailboxRow(SmsMailboxScreen* screen, unsigned number) {
    screen->AddRow(number);
}
__attribute__((noipa)) void NFS_THISCALL AppendMailboxRecord(SmsMailboxScreen* screen, SmsRecord* record) {
    screen->AppendRecord(record);
}
void NFS_THISCALL RebuildMailbox(SmsMailboxScreen* screen) {
    screen->Rebuild();
}
void NFS_THISCALL ToggleMailbox(SmsMailboxScreen* screen, unsigned) {
    screen->ToggleCategory();
}
void NFS_THISCALL RefreshMailboxHelp(void* list) {
    auto* const screen = reinterpret_cast<SmsMailboxScreen*>(static_cast<unsigned char*>(list) - 0x2c);
    screen->RefreshHelp();
}
}

struct MailboxTail {
    void* target;
    void* engine;
};
void DispatchMailbox(SmsMailboxScreen* screen, volatile unsigned* packet,
                     MailboxTail* tail) asm("nfs_sms_mailbox_dispatch");
__attribute__((used, noipa, force_align_arg_pointer))
void DispatchMailbox(SmsMailboxScreen* screen, volatile unsigned* packet,
                     MailboxTail* tail) {
    tail->target = nullptr;
    tail->engine = nullptr;
    if (screen->HandleMessage(packet[0], packet[1], packet[2], packet[3], packet)) {
        // Only this branch transfers the original packet directly to OpenScreen.
        tail->engine = sms_detail::Engine();
        using Open = void NFS_THISCALL(void*, unsigned char*, void*, void*, char);
        tail->target = reinterpret_cast<void*>(&::nfs::frontend::screen_stack_entries::Push);
    }
}

// Native 5537A1 reuses the incoming four words and tail-jumps to OpenScreen.
// Keep that supported borrowed packet, rather than synthesizing another copy.
void NFS_THISCALL NotifyMailbox(SmsMailboxScreen*, unsigned, unsigned, unsigned,
                                unsigned) __attribute__((naked));
void NFS_THISCALL NotifyMailbox(SmsMailboxScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "push %ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov %esp,%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "sub $8,%esp\n\t"
        "lea -8(%ebp),%eax\n\t"
        "push %eax\n\t"
        "lea 8(%ebp),%eax\n\t"
        "push %eax\n\t"
        "push %ecx\n\t"
        "call nfs_sms_mailbox_dispatch\n\t"
        "add $12,%esp\n\t"
        "mov -8(%ebp),%eax\n\t"
        "mov -4(%ebp),%ecx\n\t"
        "mov %ebp,%esp\n\t"
        "pop %ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "test %eax,%eax\n\t"
        "jz 1f\n\t"
        "jmp *%eax\n\t"
        "1: ret $16");
}
void NFS_THISCALL NotifyMailboxList(SmsMailboxScreen*, unsigned, unsigned,
                                    unsigned, unsigned) __attribute__((naked));
void NFS_THISCALL NotifyMailboxList(SmsMailboxScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("sub $44,%%ecx\n\tjmp %P0" : : "i"(&NotifyMailbox));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00553260, nfs::frontend::InitializeMailbox);
NFS_DIAGNOSTIC_CODE(0x00553260, nfs::frontend::InitializeMailbox);
NFS_BIND_CODE(0x005534d0, nfs::frontend::DestroyMailbox);
NFS_DIAGNOSTIC_CODE(0x005534d0, nfs::frontend::DestroyMailbox);
NFS_BIND_CODE(0x005534b0, nfs::frontend::DeleteMailbox);
NFS_DIAGNOSTIC_CODE(0x005534b0, nfs::frontend::DeleteMailbox);
NFS_BIND_CODE(0x005534a0, nfs::frontend::DeleteMailboxList);
NFS_DIAGNOSTIC_CODE(0x005534a0, nfs::frontend::DeleteMailboxList);
NFS_BIND_CODE(0x00570de0, nfs::frontend::CreateMailbox);
NFS_DIAGNOSTIC_CODE(0x00570de0, nfs::frontend::CreateMailbox);
NFS_BIND_CODE(0x00531990, nfs::frontend::AddMailboxRow);
NFS_DIAGNOSTIC_CODE(0x00531990, nfs::frontend::AddMailboxRow);
NFS_BIND_CODE(0x0051fdf0, nfs::frontend::AppendMailboxRecord);
NFS_DIAGNOSTIC_CODE(0x0051fdf0, nfs::frontend::AppendMailboxRecord);
NFS_BIND_CODE(0x00548ae0, nfs::frontend::RebuildMailbox);
NFS_DIAGNOSTIC_CODE(0x00548ae0, nfs::frontend::RebuildMailbox);
NFS_BIND_CODE(0x00549130, nfs::frontend::ToggleMailbox);
NFS_DIAGNOSTIC_CODE(0x00549130, nfs::frontend::ToggleMailbox);
NFS_BIND_CODE(0x00531ad0, nfs::frontend::RefreshMailboxHelp);
NFS_DIAGNOSTIC_CODE(0x00531ad0, nfs::frontend::RefreshMailboxHelp);
NFS_BIND_CODE(0x005534f0, nfs::frontend::NotifyMailbox);
NFS_DIAGNOSTIC_CODE(0x005534f0, nfs::frontend::NotifyMailbox);
NFS_BIND_CODE(0x00559fa0, nfs::frontend::NotifyMailboxList);
NFS_DIAGNOSTIC_CODE(0x00559fa0, nfs::frontend::NotifyMailboxList);
