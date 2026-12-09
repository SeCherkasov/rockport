#include "game/frontend/online/ea_messenger.h"
#include "core/hook.h"

namespace nfs::frontend::messenger_entries {
using Screen = OnlineEAMessenger;
bool NFS_THISCALL Validate(Screen* self) { return self->ValidateSearch(); }
void NFS_THISCALL Count(Screen* self) { self->CountOnline(); }
void NFS_THISCALL Build(Screen* self) { self->BuildRows(); }
void NFS_THISCALL Category(Screen* self) { self->PublishCategory(); }
void NFS_THISCALL Invite(Screen* self, unsigned char online) { self->Invite(online); }
void NFS_THISCALL Search(Screen* self, const char* name) { self->Search(name); }
void NFS_THISCALL Mouse(Screen* self) { self->ApplyMouseChoice(); }
void NFS_THISCALL Destroy(Screen* self) { self->Destroy(); }
Screen* NFS_THISCALL Construct(Screen* self, void* setup) { return self->Initialize(setup); }

extern "C" Screen* MessengerDelete(Screen*, const volatile unsigned*) asm("MessengerDelete");
extern "C" Screen* MessengerCreate(void* const volatile*) asm("MessengerCreate");
extern "C" void MessengerNotify(Screen*, volatile unsigned*) asm("MessengerNotify");
extern "C" void* MessengerRebuild(Screen*, const volatile unsigned*) asm("MessengerRebuild");
extern "C" void* MessengerNext(Screen*, OptionSessionSummary* const volatile*) asm("MessengerNext");
extern "C" void MessengerStatus(Screen*, volatile unsigned*) asm("MessengerStatus");
extern "C" void MessengerSelection(Screen*, const volatile OptionSessionSummary*) asm("MessengerSelection");
extern "C" void MessengerComplete(Screen*, const volatile unsigned*) asm("MessengerComplete");
extern "C" __attribute__((noinline, used)) Screen* MessengerDelete(Screen* self, const volatile unsigned* flags) { return self->Delete(*flags); }
extern "C" __attribute__((noinline, used)) Screen* MessengerCreate(void* const volatile* setup) { return Screen::Create(*setup); }
extern "C" __attribute__((noinline, used)) void MessengerNotify(Screen* self, volatile unsigned* args) { self->Notify(args); }
extern "C" __attribute__((noinline, used)) void* MessengerRebuild(Screen* self, const volatile unsigned* announce) { return self->RebuildRoster(*announce); }
extern "C" __attribute__((noinline, used)) void* MessengerNext(Screen* self, OptionSessionSummary* const volatile* output) { return self->NextRecord(*output); }
extern "C" __attribute__((noinline, used)) void MessengerStatus(Screen* self, volatile unsigned* args) {
    self->PublishStatus(args[0], *reinterpret_cast<const volatile OptionSessionSummary*>(args + 1));
}
extern "C" __attribute__((noinline, used)) void MessengerSelection(Screen* self, const volatile OptionSessionSummary* record) { self->PublishSelection(*record); }
extern "C" __attribute__((noinline, used)) void MessengerComplete(Screen* self, const volatile unsigned* args) { self->CompleteSearch(args); }

// A by-value native record must remain the caller's physical packet across
// UI callbacks. The bridge borrows it, and the native front retires it once.
#define MESSENGER_BORROW(name, bridge, bytes) \
__attribute__((naked, noipa)) void name() { \
    asm volatile("lea 4(%esp), %eax\n\tpush %eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall " #bridge "\n\t" \
                 "add $8, %esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #bytes "\n\t"); \
}
MESSENGER_BORROW(Delete, MessengerDelete, 4)
MESSENGER_BORROW(Notify, MessengerNotify, 16)
MESSENGER_BORROW(Rebuild, MessengerRebuild, 4)
MESSENGER_BORROW(Next, MessengerNext, 4)

MESSENGER_BORROW(Complete, MessengerComplete, 8)
#undef MESSENGER_BORROW
__attribute__((naked, noipa)) void Create() {
    asm volatile("lea 4(%esp), %eax\n\tpush %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call MessengerCreate\n\tadd $4, %esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t");
}
} // namespace nfs::frontend::messenger_entries

#define MESSENGER_BIND(address, method) \
NFS_BIND_CODE(address, nfs::frontend::messenger_entries::method); \
NFS_DIAGNOSTIC_CODE(address, nfs::frontend::messenger_entries::method);
MESSENGER_BIND(0x00514130, Validate)
MESSENGER_BIND(0x005240d0, Count)
MESSENGER_BIND(0x0053e500, Build)
MESSENGER_BIND(0x0053ed60, Category)
MESSENGER_BIND(0x00513ee0, Next)

MESSENGER_BIND(0x0053ec50, Invite)
MESSENGER_BIND(0x0054bc50, Search)
MESSENGER_BIND(0x0053e2f0, Complete)
MESSENGER_BIND(0x0055f0e0, Rebuild)
MESSENGER_BIND(0x005573c0, Mouse)
MESSENGER_BIND(0x00561e00, Construct)
MESSENGER_BIND(0x00561f30, Notify)
MESSENGER_BIND(0x0053e210, Destroy)
MESSENGER_BIND(0x0054bc30, Delete)
MESSENGER_BIND(0x00563bf0, Create)
#undef MESSENGER_BIND

namespace nfs::frontend {
__attribute__((naked, noipa)) void NFS_THISCALL PublishMessengerStatus(OnlineEAMessenger*, unsigned, OptionSessionSummary) {
    asm volatile("lea 4(%esp), %eax\n\tpush %eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall MessengerStatus\n\tadd $8, %esp\n\t.cfi_adjust_cfa_offset -8\n\tret $640\n\t");
}
__attribute__((naked, noipa)) void NFS_THISCALL PublishMessengerSelection(OnlineEAMessenger*, OptionSessionSummary) {
    asm volatile("lea 4(%esp), %eax\n\tpush %eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall MessengerSelection\n\tadd $8, %esp\n\t.cfi_adjust_cfa_offset -8\n\tret $636\n\t");
}
}
NFS_BIND_CODE(0x0053ede0, nfs::frontend::PublishMessengerStatus);
NFS_DIAGNOSTIC_CODE(0x0053ede0, nfs::frontend::PublishMessengerStatus);
NFS_BIND_CODE(0x0053f1a0, nfs::frontend::PublishMessengerSelection);
NFS_DIAGNOSTIC_CODE(0x0053f1a0, nfs::frontend::PublishMessengerSelection);
