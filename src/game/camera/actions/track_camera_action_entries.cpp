#include "game/camera/actions/camera_action_deletion_entries.h"
#include "game/camera/actions/track_camera_action.h"
#include "core/hook.h"
namespace nfs::camera {
extern "C" TrackCameraAction* TrackActionConstructBody(
    TrackCameraAction* self,const volatile TrackActionArguments* actual) {
    return TrackCameraAction::ConstructArguments(self,*actual);
}
extern "C" void TrackActionUpdateBody(
    TrackCameraAction* self,const volatile unsigned* actual) { self->UpdateArgument(*actual); }
extern "C" void TrackActionAcquireBody(TrackCameraAction* self) { self->AcquireCar(); }
extern "C" void TrackActionDropBody(TrackCameraAction* self,void* candidate) {
    self->DropBindings(candidate);
}
extern "C" TrackCameraAction* TrackActionDeleteBody(
    TrackCameraAction* self,const volatile unsigned* actual) {
    return TrackCameraAction::DeleteArgument(self,*actual);
}
// EBP anchors the original public packets; the helper receives their address.
__attribute__((naked,noipa)) void* NFS_THISCALL ConstructTrackCameraAction(
    [[maybe_unused]] void*,[[maybe_unused]] void*,[[maybe_unused]] void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        : : [body] "i"(&TrackActionConstructBody));
}
__attribute__((naked,noipa)) void NFS_THISCALL UpdateTrackCameraAction(
    [[maybe_unused]] void*,[[maybe_unused]] unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&TrackActionUpdateBody));
}
// Acquire explicitly preserves native ECX=self, including the callback paths.
__attribute__((naked,noipa)) void NFS_THISCALL AcquireTrackCameraAction([[maybe_unused]] void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpushl %%ecx\n\tpushl %%ecx\n\t"
        "call %c[body]\n\tmovl -4(%%ebp),%%ecx\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&TrackActionAcquireBody));
}
__attribute__((naked,noipa)) void NFS_THISCALL DropTrackCameraBindings(
    [[maybe_unused]] void*,[[maybe_unused]] void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpushl 8(%%ebp)\n\t"
        "subl $0x18,%%ecx\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&TrackActionDropBody));
}
__attribute__((naked,noipa)) void* NFS_THISCALL DeleteTrackCameraAction(
    [[maybe_unused]] void*,[[maybe_unused]] unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&TrackActionDeleteBody));
}
void NFS_THISCALL DestroyTrackCameraAction(void* self) {
    static_cast<TrackCameraAction*>(self)->Destroy();
}
__attribute__((noipa,optimize("no-optimize-sibling-calls"))) void* MakeTrackCameraAction(void* parameters) { return TrackCameraAction::MakeForRegistered(parameters); }
} // namespace nfs::camera
NFS_BIND_CODE(0x00485210,nfs::camera::ConstructTrackCameraAction);
NFS_DIAGNOSTIC_CODE(0x00485210,nfs::camera::ConstructTrackCameraAction);
NFS_BIND_CODE(0x004735e0,nfs::camera::AcquireTrackCameraAction);
NFS_DIAGNOSTIC_CODE(0x004735e0,nfs::camera::AcquireTrackCameraAction);
NFS_BIND_CODE(0x004736f0,nfs::camera::UpdateTrackCameraAction);
NFS_DIAGNOSTIC_CODE(0x004736f0,nfs::camera::UpdateTrackCameraAction);
NFS_BIND_CODE(0x00473560,nfs::camera::DropTrackCameraBindings);
NFS_DIAGNOSTIC_CODE(0x00473560,nfs::camera::DropTrackCameraBindings);
NFS_BIND_CODE(0x00481480,nfs::camera::DestroyTrackCameraAction);
NFS_DIAGNOSTIC_CODE(0x00481480,nfs::camera::DestroyTrackCameraAction);
NFS_BIND_CODE(0x004841a0,nfs::camera::DeleteTrackCameraAction);
NFS_DIAGNOSTIC_CODE(0x004841a0,nfs::camera::DeleteTrackCameraAction);
NFS_BIND_CODE(0x00485d40,nfs::camera::MakeTrackCameraAction);
NFS_DIAGNOSTIC_CODE(0x00485d40,nfs::camera::MakeTrackCameraAction);

NFS_BIND_CODE(0x00481660, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x18u, &nfs::camera::DeleteTrackCameraAction>);
NFS_DIAGNOSTIC_CODE(0x00481660, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x18u, &nfs::camera::DeleteTrackCameraAction>);
NFS_BIND_CODE(0x00481670, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x20u, &nfs::camera::DeleteTrackCameraAction>);
NFS_DIAGNOSTIC_CODE(0x00481670, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x20u, &nfs::camera::DeleteTrackCameraAction>);
