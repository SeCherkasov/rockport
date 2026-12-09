#include "game/camera/actions/camera_action_deletion_entries.h"
#include "game/camera/actions/roadside_camera_action.h"
#include "core/hook.h"
namespace nfs::camera {
extern "C" RoadsideCameraAction* RoadsideActionConstructBody(
    RoadsideCameraAction* self,const volatile RoadsideActionArguments* actual) {
    return RoadsideCameraAction::ConstructArguments(self,*actual);
}
extern "C" void RoadsideActionUpdateBody(
    RoadsideCameraAction* self,const volatile unsigned* actual) { self->UpdateArgument(*actual); }
extern "C" void RoadsideActionAcquireBody(RoadsideCameraAction* self) { self->AcquireCar(); }
extern "C" void RoadsideActionDropBody(RoadsideCameraAction* self,void* candidate) {
    self->DropBindings(candidate);
}
extern "C" RoadsideCameraAction* RoadsideActionDeleteBody(
    RoadsideCameraAction* self,const volatile unsigned* actual) {
    return RoadsideCameraAction::DeleteArgument(self,*actual);
}
// EBP anchors the original public packets; the helper receives their address.
__attribute__((naked,noipa)) void* NFS_THISCALL ConstructRoadsideCameraAction(
    [[maybe_unused]] void*,[[maybe_unused]] void*,[[maybe_unused]] void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        : : [body] "i"(&RoadsideActionConstructBody));
}
__attribute__((naked,noipa)) void NFS_THISCALL UpdateRoadsideCameraAction(
    [[maybe_unused]] void*,[[maybe_unused]] unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&RoadsideActionUpdateBody));
}
// Acquire explicitly preserves native ECX=self, including the callback paths.
__attribute__((naked,noipa)) void NFS_THISCALL AcquireRoadsideCameraAction([[maybe_unused]] void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpushl %%ecx\n\tpushl %%ecx\n\t"
        "call %c[body]\n\tmovl -4(%%ebp),%%ecx\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&RoadsideActionAcquireBody));
}
__attribute__((naked,noipa)) void NFS_THISCALL DropRoadsideCameraBindings(
    [[maybe_unused]] void*,[[maybe_unused]] void*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpushl 8(%%ebp)\n\t"
        "subl $0x18,%%ecx\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&RoadsideActionDropBody));
}
__attribute__((naked,noipa)) void* NFS_THISCALL DeleteRoadsideCameraAction(
    [[maybe_unused]] void*,[[maybe_unused]] unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[body]\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [body] "i"(&RoadsideActionDeleteBody));
}
void NFS_THISCALL DestroyRoadsideCameraAction(void* self) {
    static_cast<RoadsideCameraAction*>(self)->Destroy();
}
__attribute__((noipa,optimize("no-optimize-sibling-calls"))) void* MakeRoadsideCameraAction(void* parameters) { return RoadsideCameraAction::MakeForRegistered(parameters); }
} // namespace nfs::camera
NFS_BIND_CODE(0x00484fc0,nfs::camera::ConstructRoadsideCameraAction);
NFS_DIAGNOSTIC_CODE(0x00484fc0,nfs::camera::ConstructRoadsideCameraAction);
NFS_BIND_CODE(0x004732e0,nfs::camera::AcquireRoadsideCameraAction);
NFS_DIAGNOSTIC_CODE(0x004732e0,nfs::camera::AcquireRoadsideCameraAction);
NFS_BIND_CODE(0x004733f0,nfs::camera::UpdateRoadsideCameraAction);
NFS_DIAGNOSTIC_CODE(0x004733f0,nfs::camera::UpdateRoadsideCameraAction);
NFS_BIND_CODE(0x00473260,nfs::camera::DropRoadsideCameraBindings);
NFS_DIAGNOSTIC_CODE(0x00473260,nfs::camera::DropRoadsideCameraBindings);
NFS_BIND_CODE(0x00481280,nfs::camera::DestroyRoadsideCameraAction);
NFS_DIAGNOSTIC_CODE(0x00481280,nfs::camera::DestroyRoadsideCameraAction);
NFS_BIND_CODE(0x00484170,nfs::camera::DeleteRoadsideCameraAction);
NFS_DIAGNOSTIC_CODE(0x00484170,nfs::camera::DeleteRoadsideCameraAction);
NFS_BIND_CODE(0x00485c70,nfs::camera::MakeRoadsideCameraAction);
NFS_DIAGNOSTIC_CODE(0x00485c70,nfs::camera::MakeRoadsideCameraAction);

NFS_BIND_CODE(0x00481460, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x18u, &nfs::camera::DeleteRoadsideCameraAction>);
NFS_DIAGNOSTIC_CODE(0x00481460, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x18u, &nfs::camera::DeleteRoadsideCameraAction>);
NFS_BIND_CODE(0x00481470, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x20u, &nfs::camera::DeleteRoadsideCameraAction>);
NFS_DIAGNOSTIC_CODE(0x00481470, nfs::camera::DeleteCameraActionWithBorrowedFlags<0x20u, &nfs::camera::DeleteRoadsideCameraAction>);
