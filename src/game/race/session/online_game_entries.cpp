#include "game/race/session/online_game.h"
#include "core/hook.h"

namespace nfs::race {
struct OnlineGameEntries {
    static void* Create(const volatile unsigned& first,
                        const volatile unsigned& second,
                        const volatile unsigned& third) {
        OnlineGame* const game = OnlineGame::CreateArguments(first, second, third);
        return reinterpret_cast<void*>(game != nullptr
            ? reinterpret_cast<unsigned>(game) + 0x2cu : 0u);
    }
};
OnlineGame* NFS_THISCALL OnlineGame_Construct(void* storage,
        unsigned, unsigned, unsigned, unsigned) {
    return OnlineGame::Initialize(storage);
}
// Borrow all three original factory cells through allocation callbacks.
__attribute__((naked)) void* OnlineGame_Create(unsigned, unsigned, unsigned) {
    asm volatile("movl %%esp,%%eax\n\tleal 12(%%eax),%%ecx\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tleal 8(%%eax),%%ecx\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tleal 4(%%eax),%%ecx\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $12,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 :: "i"(&OnlineGameEntries::Create));
}
}  // namespace nfs::race
NFS_BIND_CODE(0x006f9bb0, nfs::race::OnlineGame_Construct);
NFS_DIAGNOSTIC_CODE(0x006f9bb0, nfs::race::OnlineGame_Construct);
NFS_BIND_CODE(0x006f9e10, nfs::race::OnlineGame_Create);
NFS_DIAGNOSTIC_CODE(0x006f9e10, nfs::race::OnlineGame_Create);
