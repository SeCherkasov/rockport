#include "game/sim/quick_game.h"

#include "core/hook.h"

namespace nfs::sim {

// Retail defaults in native interface tables. Keep their exact stack return.
__attribute__((naked, noipa)) void NFS_THISCALL QuickGameVehicleCacheRemoved(VehicleCacheInterface*, unsigned) {
    asm volatile("ret $4");
}

struct QuickGameLifecycleEntries {
    static QuickGame* Delete(QuickGame* game, const volatile unsigned* flags) {
        return game->DeleteArgument(*flags);
    }
    static void* Create(const volatile unsigned* first,
                        const volatile unsigned* second,
                        const volatile unsigned* third) {
        QuickGame* const game = QuickGame::CreateArguments(*first, *second, *third);
        return game != nullptr ? reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(game) + 0x2cu) : nullptr;
    }
};
namespace {
struct ConstructorArguments { unsigned word[4]; };
}
QuickGame* NFS_THISCALL QuickGame_Initialize(void* storage, ConstructorArguments) {
    return QuickGame::Initialize(storage);
}
void NFS_THISCALL QuickGame_Destroy(void* storage) {
    static_cast<QuickGame*>(storage)->Destroy();
}
__attribute__((naked)) QuickGame* NFS_THISCALL QuickGame_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&QuickGameLifecycleEntries::Delete));
}
__attribute__((naked)) void* QuickGame_Create(unsigned, unsigned, unsigned) {
    asm volatile("lea 12(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 12(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 12(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tret"
                 :: "i"(&QuickGameLifecycleEntries::Create));
}

template <unsigned Offset>
void* NFS_THISCALL DeleteQuickGameFromInterface(void* face, unsigned flags) {
    return QuickGame::FromInterface(face, Offset).Delete(flags);
}

template <unsigned Offset>
void* NFS_THISCALL DeleteQuickGameDerivedFromInterface(void* face, unsigned flags) {
    return QuickGame::DeleteWithDerivedInterfaces(static_cast<char*>(face) - Offset, flags);
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006f9800, nfs::sim::QuickGame_Initialize);
NFS_DIAGNOSTIC_CODE(0x006f9800, nfs::sim::QuickGame_Initialize);
NFS_BIND_CODE(0x006f8790, nfs::sim::QuickGame_Destroy);
NFS_DIAGNOSTIC_CODE(0x006f8790, nfs::sim::QuickGame_Destroy);
NFS_BIND_CODE(0x006f9a50, nfs::sim::QuickGame_Delete);
NFS_DIAGNOSTIC_CODE(0x006f9a50, nfs::sim::QuickGame_Delete);
NFS_BIND_CODE(0x006f9a80, nfs::sim::QuickGame_Create);
NFS_DIAGNOSTIC_CODE(0x006f9a80, nfs::sim::QuickGame_Create);

NFS_BIND_CODE(0x006f8900, nfs::sim::DeleteQuickGameFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f8900, nfs::sim::DeleteQuickGameFromInterface<0x08u>);
NFS_BIND_CODE(0x006f8910, nfs::sim::DeleteQuickGameFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f8910, nfs::sim::DeleteQuickGameFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f8920, nfs::sim::DeleteQuickGameFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f8920, nfs::sim::DeleteQuickGameFromInterface<0x38u>);
NFS_BIND_CODE(0x006f8930, nfs::sim::DeleteQuickGameFromInterface<0x48u>);
NFS_DIAGNOSTIC_CODE(0x006f8930, nfs::sim::DeleteQuickGameFromInterface<0x48u>);
NFS_BIND_CODE(0x006f8940, nfs::sim::DeleteQuickGameFromInterface<0x50u>);
NFS_DIAGNOSTIC_CODE(0x006f8940, nfs::sim::DeleteQuickGameFromInterface<0x50u>);
NFS_BIND_CODE(0x006f8950, nfs::sim::DeleteQuickGameFromInterface<0x58u>);
NFS_DIAGNOSTIC_CODE(0x006f8950, nfs::sim::DeleteQuickGameFromInterface<0x58u>);
NFS_BIND_CODE(0x006f8960, nfs::sim::DeleteQuickGameFromInterface<0x60u>);
NFS_DIAGNOSTIC_CODE(0x006f8960, nfs::sim::DeleteQuickGameFromInterface<0x60u>);
NFS_BIND_CODE(0x006f89b0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f89b0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x08u>);
NFS_BIND_CODE(0x006f89c0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f89c0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f89d0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f89d0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x38u>);
NFS_BIND_CODE(0x006f89e0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x48u>);
NFS_DIAGNOSTIC_CODE(0x006f89e0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x48u>);
NFS_BIND_CODE(0x006f89f0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x50u>);
NFS_DIAGNOSTIC_CODE(0x006f89f0, nfs::sim::DeleteQuickGameDerivedFromInterface<0x50u>);
NFS_BIND_CODE(0x006f8a00, nfs::sim::DeleteQuickGameDerivedFromInterface<0x58u>);
NFS_DIAGNOSTIC_CODE(0x006f8a00, nfs::sim::DeleteQuickGameDerivedFromInterface<0x58u>);
NFS_BIND_CODE(0x006f8a10, nfs::sim::DeleteQuickGameDerivedFromInterface<0x60u>);
NFS_DIAGNOSTIC_CODE(0x006f8a10, nfs::sim::DeleteQuickGameDerivedFromInterface<0x60u>);

namespace nfs::sim {
__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadGameBreaker(const GameStateInterface*) {
    asm volatile("movb %c0(%%ecx), %%al\n\tret"
                 :: "i"(offsetof(QuickGame, gameBreaker) - offsetof(QuickGame, controlsInterface)));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f88e0, nfs::sim::ReadGameBreaker);
NFS_DIAGNOSTIC_CODE(0x006f88e0, nfs::sim::ReadGameBreaker);

NFS_BIND_CODE(0x006ea000, nfs::sim::QuickGameVehicleCacheRemoved);
NFS_DIAGNOSTIC_CODE(0x006ea000, nfs::sim::QuickGameVehicleCacheRemoved);
