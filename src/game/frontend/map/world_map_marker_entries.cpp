#include "game/frontend/map/world_map_screen.h"
#include "core/hook.h"

namespace nfs::frontend::world_map_marker_entries {
void __attribute__((noipa, force_align_arg_pointer)) DragBody(WorldMapScreen* self, volatile float* steps) {
    self->DragMarker(steps);
}
void __attribute__((noipa, force_align_arg_pointer)) CursorBody(WorldMapScreen* self, volatile float* zoom) {
    self->PanToCursor(*zoom);
}
void __attribute__((noipa, force_align_arg_pointer)) PlacementBody(WorldMapScreen* self, volatile unsigned* input) {
    self->UpdateMarkerPlacement(*input);
}

// All three entries expose their ORIGINAL writable argument cells. In
// particular, no copy hides the native S4/S8 stores from an aliased caller.
void NFS_THISCALL __attribute__((naked,noipa)) Drag(WorldMapScreen*,float,float) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $8" : : "i"(&DragBody) : "memory");
}
void NFS_THISCALL __attribute__((naked,noipa)) Cursor(WorldMapScreen*,float) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $4" : : "i"(&CursorBody) : "memory");
}
void NFS_THISCALL __attribute__((naked,noipa)) Placement(WorldMapScreen*,unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $4" : : "i"(&PlacementBody) : "memory");
}
unsigned char NFS_THISCALL __attribute__((force_align_arg_pointer)) Nearest(WorldMapScreen* self) {
    return self->FindNearestMarker(); // Original contract is AL, not full EAX.
}
} // namespace nfs::frontend::world_map_marker_entries
NFS_BIND_CODE(0x00530660,nfs::frontend::world_map_marker_entries::Drag);
NFS_DIAGNOSTIC_CODE(0x00530660,nfs::frontend::world_map_marker_entries::Drag);
NFS_BIND_CODE(0x00530A60,nfs::frontend::world_map_marker_entries::Nearest);
NFS_DIAGNOSTIC_CODE(0x00530A60,nfs::frontend::world_map_marker_entries::Nearest);
NFS_BIND_CODE(0x00530C10,nfs::frontend::world_map_marker_entries::Cursor);
NFS_DIAGNOSTIC_CODE(0x00530C10,nfs::frontend::world_map_marker_entries::Cursor);
NFS_BIND_CODE(0x00552F40,nfs::frontend::world_map_marker_entries::Placement);
NFS_DIAGNOSTIC_CODE(0x00552F40,nfs::frontend::world_map_marker_entries::Placement);
