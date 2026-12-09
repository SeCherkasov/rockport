#include "game/frontend/garage/garage_car_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::garage_car_entries {
GarageCarSelectionScreen* NFS_THISCALL Initialize(void* self, void* setup) {
    return static_cast<GarageCarSelectionScreen*>(self)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* self) {
    static_cast<GarageCarSelectionScreen*>(self)->Destroy();
}
void NFS_THISCALL Icons(void* self) {
    static_cast<GarageCarSelectionScreen*>(self)->BuildIcons();
}
void NFS_THISCALL Rows(void* self) {
    static_cast<GarageCarSelectionScreen*>(self)->RebuildCars();
}
void NFS_THISCALL Selection(void* self) {
    static_cast<GarageCarSelectionScreen*>(self)->PublishSelection();
}
void NFS_THISCALL Board(void* scroller) {
    auto* const screen = reinterpret_cast<GarageCarSelectionScreen*>(
        static_cast<unsigned char*>(scroller) - 0x2c);
    screen->RefreshBoard();
}
int NFS_THISCALL Filter(void* self, unsigned key, int value) {
    return static_cast<GarageCarSelectionScreen*>(self)->FilterAction(key, value);
}
void NotifyBorrowed(GarageCarSelectionScreen* self, const volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
GarageCarSelectionScreen* DeleteBorrowed(GarageCarSelectionScreen* self,
                                        const volatile unsigned* flags) {
    return self->Delete(*flags);
}
// These three entry views expose the real incoming packet. No outgoing
// packet shape is imposed on the ordinary C++ operations.
__attribute__((naked, noipa)) void NFS_THISCALL Notify(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        :: "i"(&NotifyBorrowed) : "memory");
}
__attribute__((naked, noipa)) GarageCarSelectionScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) GarageCarSelectionScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&GarageCarSelectionScreen::Create) : "memory");
}
__attribute__((naked, noipa)) GarageCarSelectionScreen* NFS_THISCALL DeleteScroller(void*, unsigned) {
    asm volatile("sub $0x2c,%%ecx\n\tjmp %P0" :: "i"(&Delete) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL NotifyScroller(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("sub $0x2c,%%ecx\n\tjmp %P0" :: "i"(&Notify) : "memory");
}
} // namespace nfs::frontend::garage_car_entries

#define GARAGE_CAR_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::garage_car_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::garage_car_entries::name)
GARAGE_CAR_ENTRY(0x007c12c0, Initialize);
GARAGE_CAR_ENTRY(0x007c13b0, Destroy);
GARAGE_CAR_ENTRY(0x007c1390, Delete);
GARAGE_CAR_ENTRY(0x00571680, Create);
GARAGE_CAR_ENTRY(0x007be7d0, Icons);
GARAGE_CAR_ENTRY(0x007b9740, Rows);
GARAGE_CAR_ENTRY(0x007b3680, Selection);
GARAGE_CAR_ENTRY(0x007be490, Notify);
GARAGE_CAR_ENTRY(0x007b9930, Board);
GARAGE_CAR_ENTRY(0x007a7410, Filter);
GARAGE_CAR_ENTRY(0x007c1380, DeleteScroller);
GARAGE_CAR_ENTRY(0x007c13e0, NotifyScroller);
#undef GARAGE_CAR_ENTRY
