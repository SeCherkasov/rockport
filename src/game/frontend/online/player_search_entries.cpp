#include "game/frontend/online/player_search_detail.h"
#include "core/hook.h"

namespace nfs::frontend::player_search_entries {
using Screen = OnlinePlayerSearchScreen;
Screen* NFS_THISCALL Initialize(Screen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* self) {
    self->Destroy();
}
void NFS_THISCALL ResetInput(Screen* self) {
    self->ResetInput();
}
Screen* DeleteIncoming(Screen* self, const volatile unsigned char* flags) {
    return self->Delete(flags);
}
Screen* CreateIncoming(const volatile unsigned* setup) {
    return Screen::Create(*setup);
}
void DispatchIncoming(Screen* self, volatile unsigned* arguments,
                      Screen::ForwardedMessage* result) {
    *result = self->HandleMessage(arguments);
}

__attribute__((naked, noipa)) Screen* NFS_THISCALL Delete(Screen*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteIncoming) : "memory");
}
__attribute__((naked, noipa)) Screen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateIncoming) : "memory");
}
// Native 53f3ca/53f441 rewrites the four original words and jumps to Emit.
// Preserve that same packet for the target, including a null engine value.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(
    Screen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
                 "lea 12(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "mov (%%esp),%%ecx\n\tcmpl $0,4(%%esp)\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "jne 1f\n\tret $16\n\t1: jmp %P1"
                 :: "i"(&DispatchIncoming), "i"(&Emit_516be0) : "memory");
}
}  // namespace nfs::frontend::player_search_entries

#define PLAYER_SEARCH_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::player_search_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::player_search_entries::name)
PLAYER_SEARCH_ENTRY(0x0054c010, Initialize);
PLAYER_SEARCH_ENTRY(0x00514190, Destroy);
PLAYER_SEARCH_ENTRY(0x00524160, Delete);
PLAYER_SEARCH_ENTRY(0x00557750, Create);
PLAYER_SEARCH_ENTRY(0x0053f470, ResetInput);
PLAYER_SEARCH_ENTRY(0x0053f380, Notify);
#undef PLAYER_SEARCH_ENTRY
