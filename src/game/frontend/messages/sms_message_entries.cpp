#include "game/frontend/messages/sms_message_detail.h"
#include "core/hook.h"

namespace nfs::frontend::sms_message_entries {
SMSMessageScreen* InitializeBorrowed(SMSMessageScreen* screen, void* volatile* setup) {
    return screen->Initialize(*setup);
}
// 55387f publishes the event pointer into the true original setup formal.
__attribute__((naked, noipa)) SMSMessageScreen* NFS_THISCALL Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&InitializeBorrowed) : "memory");
}
void NFS_THISCALL Destroy(void* screen) { static_cast<SMSMessageScreen*>(screen)->Destroy(); }
void NFS_THISCALL Notify(void* screen, unsigned message, unsigned, unsigned, unsigned) {
    static_cast<SMSMessageScreen*>(screen)->HandleMessage(message);
}
void NFS_THISCALL Refresh(void* screen) { static_cast<SMSMessageScreen*>(screen)->RefreshText(); }
void NFS_THISCALL PublishHeader(void* screen) { static_cast<SMSMessageScreen*>(screen)->PublishHeader(); }
SMSMessageScreen* DeleteBorrowed(SMSMessageScreen* screen, const volatile unsigned* flags) {
    return screen->Delete(*flags);
}
__attribute__((naked, noipa)) SMSMessageScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) SMSMessageScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SMSMessageScreen::Create) : "memory");
}
} // namespace nfs::frontend::sms_message_entries

#define SMS_MESSAGE_ENTRY(address, entry) \
    NFS_BIND_CODE(address, nfs::frontend::sms_message_entries::entry); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::sms_message_entries::entry)
SMS_MESSAGE_ENTRY(0x00553810, Initialize);
SMS_MESSAGE_ENTRY(0x00511ef0, Destroy);
SMS_MESSAGE_ENTRY(0x00531d40, Notify);
SMS_MESSAGE_ENTRY(0x00549150, Refresh);
SMS_MESSAGE_ENTRY(0x00531cf0, PublishHeader);
SMS_MESSAGE_ENTRY(0x0051fec0, Delete);
SMS_MESSAGE_ENTRY(0x00570e40, Create);
#undef SMS_MESSAGE_ENTRY
