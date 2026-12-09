#include "game/frontend/online/room_car_selection.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::room_car_entries {
using Screen = OnlineRoomCarSelection;
void NFS_THISCALL Setup(Screen* screen) { screen->Setup(); }
void NFS_THISCALL Rebuild(Screen* screen) { screen->RebuildCars(); }
void NFS_THISCALL Bonus(Screen* screen) { screen->AppendBonusCars(); }
unsigned NFS_THISCALL Select(Screen* screen, unsigned payload) { return screen->SelectPayloadRaw(payload); }
void NFS_THISCALL Previous(Screen* screen) { screen->PreviousCategory(); }
void NFS_THISCALL Preview(Screen* screen) { screen->RefreshPreview(); }
void NFS_THISCALL Label(Screen* screen) { screen->RefreshCarLabel(); }
void NFS_THISCALL Statistics(Screen* screen) { screen->RefreshStatistics(); }
void NFS_THISCALL Destroy(Screen* screen) { screen->Destroy(); }
Screen* NFS_THISCALL Construct(Screen* screen, void* setup) { return screen->Initialize(setup); }
void NFS_THISCALL Notify(Screen* screen, unsigned message, unsigned first, unsigned second, unsigned third) {
    screen->Notify(message, first, second, third);
}

extern "C" void RoomCarsAdvance(Screen*, const volatile unsigned*) asm("RoomCarsAdvance");
extern "C" void RoomCarsArrow(Screen*, void* const volatile*) asm("RoomCarsArrow");
extern "C" Screen* RoomCarsDelete(Screen*, const volatile unsigned*) asm("RoomCarsDelete");
extern "C" Screen* RoomCarsCreate(void* const volatile*) asm("RoomCarsCreate");
extern "C" void RoomCarsStatistics(const volatile Screen::StatisticsArguments*) asm("RoomCarsStatistics");

extern "C" __attribute__((noinline, used))
void RoomCarsAdvance(Screen* screen, const volatile unsigned* forward) { screen->Advance(*forward); }
extern "C" __attribute__((noinline, used))
void RoomCarsArrow(Screen* screen, void* const volatile* message) { screen->HandleArrow(*message); }
extern "C" __attribute__((noinline, used))
Screen* RoomCarsDelete(Screen* screen, const volatile unsigned* flags) { return screen->Delete(*flags); }
extern "C" __attribute__((noinline, used))
Screen* RoomCarsCreate(void* const volatile* setup) { return Screen::Create(*setup); }
extern "C" __attribute__((noinline, used))
void RoomCarsStatistics(const volatile Screen::StatisticsArguments* arguments) {
    Screen::InitializeStatistics(*arguments);
}

// Borrow the physical incoming cells; callbacks may update them before the
// owner reads forward, the arrow pointer, delete flags, or factory setup.
#define ROOM_CARS_BORROWED_ENTRY(name, bridge) \
__attribute__((naked, noipa)) void name() { \
    asm volatile( \
        "lea 4(%esp), %eax\n\t" \
        "push %eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "push %ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call " #bridge "\n\t" \
        "add $8, %esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
        "ret $4\n\t"); \
}
ROOM_CARS_BORROWED_ENTRY(Advance, RoomCarsAdvance)
ROOM_CARS_BORROWED_ENTRY(Arrow, RoomCarsArrow)
ROOM_CARS_BORROWED_ENTRY(Delete, RoomCarsDelete)
#undef ROOM_CARS_BORROWED_ENTRY

__attribute__((naked, noipa)) void Create() {
    asm volatile(
        "lea 4(%esp), %eax\n\t"
        "push %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call RoomCarsCreate\n\t"
        "add $4, %esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t");
}
__attribute__((naked, noipa)) void InitializeStatistics() {
    asm volatile(
        "lea 4(%esp), %eax\n\t"
        "push %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call RoomCarsStatistics\n\t"
        "add $4, %esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t");
}
} // namespace nfs::frontend::room_car_entries

NFS_BIND_CODE(0x005137f0, nfs::frontend::room_car_entries::InitializeStatistics);
NFS_DIAGNOSTIC_CODE(0x005137f0, nfs::frontend::room_car_entries::InitializeStatistics);
NFS_BIND_CODE(0x005231a0, nfs::frontend::room_car_entries::Select);
NFS_DIAGNOSTIC_CODE(0x005231a0, nfs::frontend::room_car_entries::Select);
NFS_BIND_CODE(0x005231f0, nfs::frontend::room_car_entries::Bonus);
NFS_DIAGNOSTIC_CODE(0x005231f0, nfs::frontend::room_car_entries::Bonus);
NFS_BIND_CODE(0x00523880, nfs::frontend::room_car_entries::Label);
NFS_DIAGNOSTIC_CODE(0x00523880, nfs::frontend::room_car_entries::Label);
NFS_BIND_CODE(0x00523930, nfs::frontend::room_car_entries::Statistics);
NFS_DIAGNOSTIC_CODE(0x00523930, nfs::frontend::room_car_entries::Statistics);
NFS_BIND_CODE(0x00523af0, nfs::frontend::room_car_entries::Preview);
NFS_DIAGNOSTIC_CODE(0x00523af0, nfs::frontend::room_car_entries::Preview);
NFS_BIND_CODE(0x0054b230, nfs::frontend::room_car_entries::Destroy);
NFS_DIAGNOSTIC_CODE(0x0054b230, nfs::frontend::room_car_entries::Destroy);
NFS_BIND_CODE(0x00556520, nfs::frontend::room_car_entries::Delete);
NFS_DIAGNOSTIC_CODE(0x00556520, nfs::frontend::room_car_entries::Delete);
NFS_BIND_CODE(0x00556540, nfs::frontend::room_car_entries::Rebuild);
NFS_DIAGNOSTIC_CODE(0x00556540, nfs::frontend::room_car_entries::Rebuild);
NFS_BIND_CODE(0x005566b0, nfs::frontend::room_car_entries::Previous);
NFS_DIAGNOSTIC_CODE(0x005566b0, nfs::frontend::room_car_entries::Previous);
NFS_BIND_CODE(0x005566e0, nfs::frontend::room_car_entries::Advance);
NFS_DIAGNOSTIC_CODE(0x005566e0, nfs::frontend::room_car_entries::Advance);
NFS_BIND_CODE(0x0055e350, nfs::frontend::room_car_entries::Arrow);
NFS_DIAGNOSTIC_CODE(0x0055e350, nfs::frontend::room_car_entries::Arrow);
NFS_BIND_CODE(0x0055e520, nfs::frontend::room_car_entries::Notify);
NFS_DIAGNOSTIC_CODE(0x0055e520, nfs::frontend::room_car_entries::Notify);
NFS_BIND_CODE(0x0055e700, nfs::frontend::room_car_entries::Setup);
NFS_DIAGNOSTIC_CODE(0x0055e700, nfs::frontend::room_car_entries::Setup);
NFS_BIND_CODE(0x00561c50, nfs::frontend::room_car_entries::Construct);
NFS_DIAGNOSTIC_CODE(0x00561c50, nfs::frontend::room_car_entries::Construct);
NFS_BIND_CODE(0x00563b90, nfs::frontend::room_car_entries::Create);
NFS_DIAGNOSTIC_CODE(0x00563b90, nfs::frontend::room_car_entries::Create);
