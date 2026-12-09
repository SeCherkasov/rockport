#include "game/frontend/screens/track_selection_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::track_selection_entries {
TrackSelectionScreen* NFS_THISCALL Initialize(void* self, void* setup) {
    return static_cast<TrackSelectionScreen*>(self)->Initialize(setup);
}
void NFS_THISCALL Destroy(void* self) {
    static_cast<TrackSelectionScreen*>(self)->Destroy();
}
void NFS_THISCALL Setup(void* self) {
    static_cast<TrackSelectionScreen*>(self)->Setup();
}
void NFS_THISCALL Rows(void* self) {
    static_cast<TrackSelectionScreen*>(self)->RebuildTracks();
}
void NFS_THISCALL Fields(void* self) {
    static_cast<TrackSelectionScreen*>(self)->PublishFields();
}
unsigned char NFS_THISCALL MouseWheel(void* self) {
    return static_cast<TrackSelectionScreen*>(self)->HandleMouseWheel();
}
void NotifyBorrowed(TrackSelectionScreen* self, volatile unsigned* arguments) {
    self->HandleMessage(arguments);
}
TrackSelectionScreen* DeleteBorrowed(TrackSelectionScreen* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}
void AddBorrowed(TrackSelectionScreen* self, const volatile unsigned* arguments) {
    auto* const race = reinterpret_cast<::nfs::race::RaceParameters*>(arguments[0]);
    self->TryAddTrack(race, *reinterpret_cast<const volatile int*>(arguments + 1),
                           *reinterpret_cast<const volatile int*>(arguments + 2));
}
void StepTrackBorrowed(TrackSelectionScreen* self, const volatile int* direction) {
    self->StepTrackIncoming(*direction);
}
void StepRegionBorrowed(TrackSelectionScreen* self, const volatile int* direction) {
    self->StepRegionIncoming(*direction);
}
// Only native incoming aliases need these small fronts. Outgoing calls and
// the owned operations use ordinary typed C++.
#define BORROWED_THISCALL(result, name, target, drop, ...) \
    __attribute__((naked, noipa)) result NFS_THISCALL name(void*, __VA_ARGS__) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
            "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #drop \
            :: "i"(&target) : "memory"); \
    }
BORROWED_THISCALL(void, Notify, NotifyBorrowed, 16, unsigned, unsigned, unsigned, unsigned)
BORROWED_THISCALL(TrackSelectionScreen*, Delete, DeleteBorrowed, 4, unsigned)
BORROWED_THISCALL(void, Add, AddBorrowed, 12, void*, int, int)
BORROWED_THISCALL(void, StepTrack, StepTrackBorrowed, 4, int)
BORROWED_THISCALL(void, StepRegion, StepRegionBorrowed, 4, int)
#undef BORROWED_THISCALL
__attribute__((naked, noipa)) TrackSelectionScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&TrackSelectionScreen::Create) : "memory");
}
} // namespace nfs::frontend::track_selection_entries

#define TRACK_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::track_selection_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::track_selection_entries::name)
TRACK_ENTRY(0x007c1410, Initialize);
TRACK_ENTRY(0x007ba530, Destroy);
TRACK_ENTRY(0x00570b40, Create);
TRACK_ENTRY(0x007bf440, Delete);
TRACK_ENTRY(0x007bf460, Setup);
TRACK_ENTRY(0x007ba5c0, Rows);
TRACK_ENTRY(0x007aade0, Fields);
TRACK_ENTRY(0x007c1490, Notify);
TRACK_ENTRY(0x007aac70, Add);
TRACK_ENTRY(0x007ab370, StepTrack);
TRACK_ENTRY(0x007ba760, StepRegion);
TRACK_ENTRY(0x007bf510, MouseWheel);
#undef TRACK_ENTRY
