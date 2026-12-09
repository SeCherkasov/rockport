#include "game/frontend/garage/garage_car_preview.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::garage_preview_entries {
GarageCarPreviewSession* NFS_THISCALL Initialize(void* self) {
    return static_cast<GarageCarPreviewSession*>(self)->Initialize();
}
void NFS_THISCALL Clear(void* self) {
    static_cast<GarageCarPreviewSession*>(self)->ClearHandles();
}
void NFS_THISCALL Unload(void* self) {
    static_cast<GarageCarPreviewSession*>(self)->UnloadCars();
}
void NFS_THISCALL UnloadPending(void* self) {
    static_cast<GarageCarPreviewSession*>(self)->UnloadPending();
}
void CaptureBorrowed(GarageCarPreviewSession* self, const volatile unsigned* source) {
    self->Capture(source);
}
__attribute__((naked, noipa)) void NFS_THISCALL Capture(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: "i"(&CaptureBorrowed) : "memory");
}
RideInfo* NFS_THISCALL Pending(void* self) {
    return static_cast<GarageCarPreviewSession*>(self)->PendingRide();
}
RideInfo* NFS_THISCALL Displayed(void* self) {
    return static_cast<GarageCarPreviewSession*>(self)->DisplayedRide();
}
void NFS_THISCALL Acknowledge(void* self) {
    static_cast<GarageCarPreviewSession*>(self)->AcknowledgeSelection();
}
void NFS_THISCALL Commit(void* self) {
    static_cast<GarageCarPreviewSession*>(self)->CommitIfReady();
}
GarageCarPreviewSession* Global() { return &GarageCarPreviewSession::Global(); }
void ClearGlobal() { GarageCarPreviewSession::Global().ClearHandles(); }
void ResetGlobal() { GarageCarPreviewSession::Global().UnloadCars(); }
void UpdateGlobal() { GarageCarPreviewSession::Global().CommitIfReady(); }
void Shutdown() { GarageCarPreviewSession::Storage().UnloadCars(); }
} // namespace nfs::frontend::garage_preview_entries

#define GARAGE_PREVIEW_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::garage_preview_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::garage_preview_entries::name)
GARAGE_PREVIEW_ENTRY(0x007a26a0, Initialize);
GARAGE_PREVIEW_ENTRY(0x007a26f0, Clear);
GARAGE_PREVIEW_ENTRY(0x007a2710, Unload);
GARAGE_PREVIEW_ENTRY(0x007a2770, UnloadPending);
GARAGE_PREVIEW_ENTRY(0x007a2790, Capture);
GARAGE_PREVIEW_ENTRY(0x007a2810, Pending);
GARAGE_PREVIEW_ENTRY(0x007a2820, Displayed);
GARAGE_PREVIEW_ENTRY(0x007a2840, Acknowledge);
GARAGE_PREVIEW_ENTRY(0x007a2850, Commit);
GARAGE_PREVIEW_ENTRY(0x007b41c0, Global);
GARAGE_PREVIEW_ENTRY(0x007b4220, ClearGlobal);
GARAGE_PREVIEW_ENTRY(0x007b4240, ResetGlobal);
GARAGE_PREVIEW_ENTRY(0x007b4250, UpdateGlobal);
GARAGE_PREVIEW_ENTRY(0x0088f120, Shutdown);
#undef GARAGE_PREVIEW_ENTRY
