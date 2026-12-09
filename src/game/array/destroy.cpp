#include "core/original_data/shared/camera_support_tables.h"
#include "game/car/physics/vehicle_registries.h"
#include "game/sim/interface_list_storage.h"
#include "game/camera/controllers/camera_registry_storage.h"
#include "game/array/original_data/impact_object_registry.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/state/engine_sound_registries.h"
#include "game/message/queues/registry.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/ai/navigation/traffic_observer_registry.h"
#include "game/sim/interface_index_storage.h"
#include "game/sim/bound_interface_registry.h"
#include "game/array/deleting_entry.h"
#include "game/sim/smackable_physics_registry.h"
#include "game/world/render/view_listener_registry.h"
#include "game/world/collision/collider_registry.h"
#include "platform/native_frame_unwind.h"

#include "core/hook.h"
#include "game/array/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Array destruction policies and their original deleting vtable entries.

namespace nfs::array {

template <>
void NFS_THISCALL Destroy<Vtables_480940>(void* self) {
    // Preserve this instantiation's original EH frame, publications and replies.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push OFFSET FLAT:" NFS_ASM_CODE(8824072) "\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "push edi\n\t"
        "mov DWORD PTR [esp+0x8],esi\n\t"
        "mov DWORD PTR [esi],OFFSET FLAT:" NFS_ASM_AT(rdata_00895028, +0x0, 0x00895028) "\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "xor edi,edi\n\t"
        "cmp eax,edi\n\t"
        "mov DWORD PTR [esp+0x14],edi\n\t"
        "jle .Larray480940_48097a_%=\n\t"
        "mov ecx,eax\n\t"
        ".Larray480940_480973_%=:\n\t"
        "dec ecx\n\t"
        "dec eax\n\t"
        "jne .Larray480940_480973_%=\n\t"
        "mov DWORD PTR [esi+0xc],ecx\n\t"
        ".Larray480940_48097a_%=:\n\t"
        "mov eax,DWORD PTR [esi+0x4]\n\t"
        "cmp eax,edi\n\t"
        "je .Larray480940_480997_%=\n\t"
        "mov ecx,DWORD PTR [esi+0x8]\n\t"
        "push ecx\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call DWORD PTR [" NFS_ASM_AT(rdata_00895028, +0x8, 0x00895030) "]\n\t"
        "mov DWORD PTR [esi+0x4],edi\n\t"
        "mov DWORD PTR [esi+0x8],edi\n\t"
        "mov DWORD PTR [esi+0xc],edi\n\t"
        ".Larray480940_480997_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "mov DWORD PTR [esi],OFFSET FLAT:" NFS_ASM_AT(cameraWordArrayPolicyDispatch, +0x0, 0x00894b74) "\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x10\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8824064) // Existing base-array unwind action.
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "jmp " NFS_ASM_CODE(4648704) "\n\t"
        NFS_ASM_ENTRY(8824072) // Existing per-function MSVC EH entry.
        "mov eax,OFFSET FLAT:" NFS_ASM_AT(rdata_008CC440, +0x8, 0x008cc448) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::array

NFS_BIND_CODE(0x0042c990, nfs::array::Destroy<nfs::array::Vtables_42c990>);
NFS_DIAGNOSTIC_CODE(0x0042c990, nfs::array::Destroy<nfs::array::Vtables_42c990>);
NFS_BIND_CODE(0x0042e540, nfs::array::Destroy<nfs::array::Vtables_42c990>);
NFS_DIAGNOSTIC_CODE(0x0042e540, nfs::array::Destroy<nfs::array::Vtables_42c990>);
NFS_BIND_CODE(0x00430930, nfs::array::Destroy<nfs::array::Vtables_42c990>);
NFS_DIAGNOSTIC_CODE(0x00430930, nfs::array::Destroy<nfs::array::Vtables_42c990>);
NFS_BIND_CODE(0x0042cbf0, nfs::array::Destroy<nfs::array::Vtables_42cbf0>);
NFS_DIAGNOSTIC_CODE(0x0042cbf0, nfs::array::Destroy<nfs::array::Vtables_42cbf0>);
NFS_BIND_CODE(0x0042cc70, nfs::array::Destroy<nfs::array::Vtables_42cc70>);
NFS_DIAGNOSTIC_CODE(0x0042cc70, nfs::array::Destroy<nfs::array::Vtables_42cc70>);
NFS_BIND_CODE(0x00480940, nfs::array::Destroy<nfs::array::Vtables_480940>);
NFS_DIAGNOSTIC_CODE(0x00480940, nfs::array::Destroy<nfs::array::Vtables_480940>);
NFS_BIND_CODE(0x004809b0, nfs::array::Destroy<nfs::array::Vtables_4809b0>);
NFS_DIAGNOSTIC_CODE(0x004809b0, nfs::array::Destroy<nfs::array::Vtables_4809b0>);
NFS_BIND_CODE(0x004c6540, nfs::array::Destroy<nfs::array::Vtables_4c6540>);
NFS_DIAGNOSTIC_CODE(0x004c6540, nfs::array::Destroy<nfs::array::Vtables_4c6540>);
NFS_BIND_CODE(0x004c8f80, nfs::array::Destroy<nfs::array::Vtables_4c8f80>);
NFS_DIAGNOSTIC_CODE(0x004c8f80, nfs::array::Destroy<nfs::array::Vtables_4c8f80>);
NFS_BIND_CODE(0x004c8ff0, nfs::array::Destroy<nfs::array::Vtables_4c8ff0>);
NFS_DIAGNOSTIC_CODE(0x004c8ff0, nfs::array::Destroy<nfs::array::Vtables_4c8ff0>);
NFS_BIND_CODE(0x004c9240, nfs::array::Destroy<nfs::array::Vtables_4c9240>);
NFS_DIAGNOSTIC_CODE(0x004c9240, nfs::array::Destroy<nfs::array::Vtables_4c9240>);
NFS_BIND_CODE(0x004c92b0, nfs::array::Destroy<nfs::array::Vtables_4c92b0>);
NFS_DIAGNOSTIC_CODE(0x004c92b0, nfs::array::Destroy<nfs::array::Vtables_4c92b0>);
NFS_BIND_CODE(0x004c9320, nfs::array::Destroy<nfs::array::Vtables_4c9320>);
NFS_DIAGNOSTIC_CODE(0x004c9320, nfs::array::Destroy<nfs::array::Vtables_4c9320>);
NFS_BIND_CODE(0x004f43f0, nfs::array::Destroy<nfs::array::Vtables_4f43f0>);
NFS_DIAGNOSTIC_CODE(0x004f43f0, nfs::array::Destroy<nfs::array::Vtables_4f43f0>);
NFS_BIND_CODE(0x004f4460, nfs::array::Destroy<nfs::array::Vtables_4f4460>);
NFS_DIAGNOSTIC_CODE(0x004f4460, nfs::array::Destroy<nfs::array::Vtables_4f4460>);
NFS_BIND_CODE(0x004f44d0, nfs::array::Destroy<nfs::array::Vtables_4f44d0>);
NFS_DIAGNOSTIC_CODE(0x004f44d0, nfs::array::Destroy<nfs::array::Vtables_4f44d0>);
NFS_BIND_CODE(0x004f4540, nfs::array::Destroy<nfs::array::Vtables_4f4540>);
NFS_DIAGNOSTIC_CODE(0x004f4540, nfs::array::Destroy<nfs::array::Vtables_4f4540>);
NFS_BIND_CODE(0x004f45b0, nfs::array::Destroy<nfs::array::Vtables_4f45b0>);
NFS_DIAGNOSTIC_CODE(0x004f45b0, nfs::array::Destroy<nfs::array::Vtables_4f45b0>);
NFS_BIND_CODE(0x006434f0, nfs::array::Destroy<nfs::array::Vtables_6434f0>);
NFS_DIAGNOSTIC_CODE(0x006434f0, nfs::array::Destroy<nfs::array::Vtables_6434f0>);
NFS_BIND_CODE(0x00643590, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x00643590, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x0067c8e0, nfs::array::Destroy<nfs::array::Vtables_67c8e0>);
NFS_DIAGNOSTIC_CODE(0x0067c8e0, nfs::array::Destroy<nfs::array::Vtables_67c8e0>);
NFS_BIND_CODE(0x0067c950, nfs::array::Destroy<nfs::array::Vtables_67c950>);
NFS_DIAGNOSTIC_CODE(0x0067c950, nfs::array::Destroy<nfs::array::Vtables_67c950>);
NFS_BIND_CODE(0x0067c9c0, nfs::array::Destroy<nfs::array::Vtables_67c9c0>);
NFS_DIAGNOSTIC_CODE(0x0067c9c0, nfs::array::Destroy<nfs::array::Vtables_67c9c0>);
NFS_BIND_CODE(0x0067ca30, nfs::array::Destroy<nfs::array::Vtables_67ca30>);
NFS_DIAGNOSTIC_CODE(0x0067ca30, nfs::array::Destroy<nfs::array::Vtables_67ca30>);
NFS_BIND_CODE(0x0067caa0, nfs::array::Destroy<nfs::array::Vtables_67caa0>);
NFS_DIAGNOSTIC_CODE(0x0067caa0, nfs::array::Destroy<nfs::array::Vtables_67caa0>);
NFS_BIND_CODE(0x0067cb10, nfs::array::Destroy<nfs::array::Vtables_67cb10>);
NFS_DIAGNOSTIC_CODE(0x0067cb10, nfs::array::Destroy<nfs::array::Vtables_67cb10>);
NFS_BIND_CODE(0x0067cb80, nfs::array::Destroy<nfs::array::Vtables_67cb80>);
NFS_DIAGNOSTIC_CODE(0x0067cb80, nfs::array::Destroy<nfs::array::Vtables_67cb80>);
NFS_BIND_CODE(0x0067cbf0, nfs::array::Destroy<nfs::array::Vtables_67cbf0>);
NFS_DIAGNOSTIC_CODE(0x0067cbf0, nfs::array::Destroy<nfs::array::Vtables_67cbf0>);
NFS_BIND_CODE(0x0067cc60, nfs::array::Destroy<nfs::array::Vtables_67cc60>);
NFS_DIAGNOSTIC_CODE(0x0067cc60, nfs::array::Destroy<nfs::array::Vtables_67cc60>);
NFS_BIND_CODE(0x0067ccd0, nfs::array::Destroy<nfs::array::Vtables_67ccd0>);
NFS_DIAGNOSTIC_CODE(0x0067ccd0, nfs::array::Destroy<nfs::array::Vtables_67ccd0>);
NFS_BIND_CODE(0x0067cd40, nfs::array::Destroy<nfs::array::Vtables_67cd40>);
NFS_DIAGNOSTIC_CODE(0x0067cd40, nfs::array::Destroy<nfs::array::Vtables_67cd40>);
NFS_BIND_CODE(0x0067cdb0, nfs::array::Destroy<nfs::array::Vtables_67cdb0>);
NFS_DIAGNOSTIC_CODE(0x0067cdb0, nfs::array::Destroy<nfs::array::Vtables_67cdb0>);
NFS_BIND_CODE(0x0067ce20, nfs::array::Destroy<nfs::array::Vtables_67ce20>);
NFS_DIAGNOSTIC_CODE(0x0067ce20, nfs::array::Destroy<nfs::array::Vtables_67ce20>);
NFS_BIND_CODE(0x0067ce90, nfs::array::Destroy<nfs::array::Vtables_67ce90>);
NFS_DIAGNOSTIC_CODE(0x0067ce90, nfs::array::Destroy<nfs::array::Vtables_67ce90>);
NFS_BIND_CODE(0x0067cf00, nfs::array::Destroy<nfs::array::Vtables_67cf00>);
NFS_DIAGNOSTIC_CODE(0x0067cf00, nfs::array::Destroy<nfs::array::Vtables_67cf00>);
NFS_BIND_CODE(0x0067cf70, nfs::array::Destroy<nfs::array::Vtables_67cf70>);
NFS_DIAGNOSTIC_CODE(0x0067cf70, nfs::array::Destroy<nfs::array::Vtables_67cf70>);
NFS_BIND_CODE(0x0067cfe0, nfs::array::Destroy<nfs::array::Vtables_67cfe0>);
NFS_DIAGNOSTIC_CODE(0x0067cfe0, nfs::array::Destroy<nfs::array::Vtables_67cfe0>);
NFS_BIND_CODE(0x0067d050, nfs::array::Destroy<nfs::array::Vtables_67d050>);
NFS_DIAGNOSTIC_CODE(0x0067d050, nfs::array::Destroy<nfs::array::Vtables_67d050>);
NFS_BIND_CODE(0x0067d0c0, nfs::array::Destroy<nfs::array::Vtables_67d0c0>);
NFS_DIAGNOSTIC_CODE(0x0067d0c0, nfs::array::Destroy<nfs::array::Vtables_67d0c0>);
NFS_BIND_CODE(0x0067d2e0, nfs::array::Destroy<nfs::array::Vtables_67d2e0>);
NFS_DIAGNOSTIC_CODE(0x0067d2e0, nfs::array::Destroy<nfs::array::Vtables_67d2e0>);
NFS_BIND_CODE(0x0067d430, nfs::array::Destroy<nfs::array::Vtables_67d430>);
NFS_DIAGNOSTIC_CODE(0x0067d430, nfs::array::Destroy<nfs::array::Vtables_67d430>);
NFS_BIND_CODE(0x0070af00, nfs::array::Destroy<nfs::array::Vtables_70af00>);
NFS_DIAGNOSTIC_CODE(0x0070af00, nfs::array::Destroy<nfs::array::Vtables_70af00>);
NFS_BIND_CODE(0x0070b1a0, nfs::array::Destroy<nfs::array::Vtables_70b1a0>);
NFS_DIAGNOSTIC_CODE(0x0070b1a0, nfs::array::Destroy<nfs::array::Vtables_70b1a0>);
NFS_BIND_CODE(0x00758890, nfs::array::Destroy<nfs::array::Vtables_758890>);
NFS_DIAGNOSTIC_CODE(0x00758890, nfs::array::Destroy<nfs::array::Vtables_758890>);
NFS_BIND_CODE(0x0077c490, nfs::array::Destroy<nfs::array::Vtables_77c490>);
NFS_DIAGNOSTIC_CODE(0x0077c490, nfs::array::Destroy<nfs::array::Vtables_77c490>);

// Bare-jmp thunks the linker kept next to the static-init tables: each one
// is five bytes of `jmp` onto an instantiation above. Same body, new address.
NFS_BIND_CODE(0x00480f60, nfs::array::Destroy<nfs::array::Vtables_480940>);
NFS_DIAGNOSTIC_CODE(0x00480f60, nfs::array::Destroy<nfs::array::Vtables_480940>);
NFS_BIND_CODE(0x004819c0, nfs::array::Destroy<nfs::array::Vtables_4809b0>);
NFS_DIAGNOSTIC_CODE(0x004819c0, nfs::array::Destroy<nfs::array::Vtables_4809b0>);
NFS_BIND_CODE(0x004840e0, nfs::array::Destroy<nfs::array::Vtables_480940>);
NFS_DIAGNOSTIC_CODE(0x004840e0, nfs::array::Destroy<nfs::array::Vtables_480940>);
NFS_BIND_CODE(0x00484540, nfs::array::Destroy<nfs::array::Vtables_4809b0>);
NFS_DIAGNOSTIC_CODE(0x00484540, nfs::array::Destroy<nfs::array::Vtables_4809b0>);
NFS_BIND_CODE(0x004cab50, nfs::array::Destroy<nfs::array::Vtables_4c9240>);
NFS_DIAGNOSTIC_CODE(0x004cab50, nfs::array::Destroy<nfs::array::Vtables_4c9240>);
NFS_BIND_CODE(0x004caec0, nfs::array::Destroy<nfs::array::Vtables_4c8f80>);
NFS_DIAGNOSTIC_CODE(0x004caec0, nfs::array::Destroy<nfs::array::Vtables_4c8f80>);
NFS_BIND_CODE(0x004caed0, nfs::array::Destroy<nfs::array::Vtables_4c8ff0>);
NFS_DIAGNOSTIC_CODE(0x004caed0, nfs::array::Destroy<nfs::array::Vtables_4c8ff0>);
NFS_BIND_CODE(0x004caee0, nfs::array::Destroy<nfs::array::Vtables_4c92b0>);
NFS_DIAGNOSTIC_CODE(0x004caee0, nfs::array::Destroy<nfs::array::Vtables_4c92b0>);
NFS_BIND_CODE(0x004cb080, nfs::array::Destroy<nfs::array::Vtables_4c9320>);
NFS_DIAGNOSTIC_CODE(0x004cb080, nfs::array::Destroy<nfs::array::Vtables_4c9320>);
NFS_BIND_CODE(0x004cc6a0, nfs::array::Destroy<nfs::array::Vtables_4c9240>);
NFS_DIAGNOSTIC_CODE(0x004cc6a0, nfs::array::Destroy<nfs::array::Vtables_4c9240>);
NFS_BIND_CODE(0x004cc760, nfs::array::Destroy<nfs::array::Vtables_4c8f80>);
NFS_DIAGNOSTIC_CODE(0x004cc760, nfs::array::Destroy<nfs::array::Vtables_4c8f80>);
NFS_BIND_CODE(0x004cc770, nfs::array::Destroy<nfs::array::Vtables_4c8ff0>);
NFS_DIAGNOSTIC_CODE(0x004cc770, nfs::array::Destroy<nfs::array::Vtables_4c8ff0>);
NFS_BIND_CODE(0x004cc780, nfs::array::Destroy<nfs::array::Vtables_4c92b0>);
NFS_DIAGNOSTIC_CODE(0x004cc780, nfs::array::Destroy<nfs::array::Vtables_4c92b0>);
NFS_BIND_CODE(0x004cc8a0, nfs::array::Destroy<nfs::array::Vtables_4c9320>);
NFS_DIAGNOSTIC_CODE(0x004cc8a0, nfs::array::Destroy<nfs::array::Vtables_4c9320>);
NFS_BIND_CODE(0x004f4c90, nfs::array::Destroy<nfs::array::Vtables_4f43f0>);
NFS_DIAGNOSTIC_CODE(0x004f4c90, nfs::array::Destroy<nfs::array::Vtables_4f43f0>);
NFS_BIND_CODE(0x004f5260, nfs::array::Destroy<nfs::array::Vtables_4f43f0>);
NFS_DIAGNOSTIC_CODE(0x004f5260, nfs::array::Destroy<nfs::array::Vtables_4f43f0>);
NFS_BIND_CODE(0x00643fb0, nfs::array::Destroy<nfs::array::Vtables_6434f0>);
NFS_DIAGNOSTIC_CODE(0x00643fb0, nfs::array::Destroy<nfs::array::Vtables_6434f0>);
NFS_BIND_CODE(0x00644230, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x00644230, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x00644840, nfs::array::Destroy<nfs::array::Vtables_6434f0>);
NFS_DIAGNOSTIC_CODE(0x00644840, nfs::array::Destroy<nfs::array::Vtables_6434f0>);
NFS_BIND_CODE(0x00644b10, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x00644b10, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x0067eaf0, nfs::array::Destroy<nfs::array::Vtables_67cb10>);
NFS_DIAGNOSTIC_CODE(0x0067eaf0, nfs::array::Destroy<nfs::array::Vtables_67cb10>);
NFS_BIND_CODE(0x0067eb00, nfs::array::Destroy<nfs::array::Vtables_67cf70>);
NFS_DIAGNOSTIC_CODE(0x0067eb00, nfs::array::Destroy<nfs::array::Vtables_67cf70>);
NFS_BIND_CODE(0x0067eb10, nfs::array::Destroy<nfs::array::Vtables_67cd40>);
NFS_DIAGNOSTIC_CODE(0x0067eb10, nfs::array::Destroy<nfs::array::Vtables_67cd40>);
NFS_BIND_CODE(0x0067eb20, nfs::array::Destroy<nfs::array::Vtables_67cc60>);
NFS_DIAGNOSTIC_CODE(0x0067eb20, nfs::array::Destroy<nfs::array::Vtables_67cc60>);
NFS_BIND_CODE(0x0067eb30, nfs::array::Destroy<nfs::array::Vtables_67ccd0>);
NFS_DIAGNOSTIC_CODE(0x0067eb30, nfs::array::Destroy<nfs::array::Vtables_67ccd0>);
NFS_BIND_CODE(0x0067eb40, nfs::array::Destroy<nfs::array::Vtables_67c9c0>);
NFS_DIAGNOSTIC_CODE(0x0067eb40, nfs::array::Destroy<nfs::array::Vtables_67c9c0>);
NFS_BIND_CODE(0x0067eb50, nfs::array::Destroy<nfs::array::Vtables_67c950>);
NFS_DIAGNOSTIC_CODE(0x0067eb50, nfs::array::Destroy<nfs::array::Vtables_67c950>);
NFS_BIND_CODE(0x0067eb60, nfs::array::Destroy<nfs::array::Vtables_67cfe0>);
NFS_DIAGNOSTIC_CODE(0x0067eb60, nfs::array::Destroy<nfs::array::Vtables_67cfe0>);
NFS_BIND_CODE(0x0067eb70, nfs::array::Destroy<nfs::array::Vtables_67cb80>);
NFS_DIAGNOSTIC_CODE(0x0067eb70, nfs::array::Destroy<nfs::array::Vtables_67cb80>);
NFS_BIND_CODE(0x0067eb80, nfs::array::Destroy<nfs::array::Vtables_67caa0>);
NFS_DIAGNOSTIC_CODE(0x0067eb80, nfs::array::Destroy<nfs::array::Vtables_67caa0>);
NFS_BIND_CODE(0x0067eb90, nfs::array::Destroy<nfs::array::Vtables_67ce20>);
NFS_DIAGNOSTIC_CODE(0x0067eb90, nfs::array::Destroy<nfs::array::Vtables_67ce20>);
NFS_BIND_CODE(0x0067eba0, nfs::array::Destroy<nfs::array::Vtables_67ce90>);
NFS_DIAGNOSTIC_CODE(0x0067eba0, nfs::array::Destroy<nfs::array::Vtables_67ce90>);
NFS_BIND_CODE(0x0067ebb0, nfs::array::Destroy<nfs::array::Vtables_67d0c0>);
NFS_DIAGNOSTIC_CODE(0x0067ebb0, nfs::array::Destroy<nfs::array::Vtables_67d0c0>);
NFS_BIND_CODE(0x0067ebc0, nfs::array::Destroy<nfs::array::Vtables_67cbf0>);
NFS_DIAGNOSTIC_CODE(0x0067ebc0, nfs::array::Destroy<nfs::array::Vtables_67cbf0>);
NFS_BIND_CODE(0x0067ebd0, nfs::array::Destroy<nfs::array::Vtables_67cf00>);
NFS_DIAGNOSTIC_CODE(0x0067ebd0, nfs::array::Destroy<nfs::array::Vtables_67cf00>);
NFS_BIND_CODE(0x0067ebe0, nfs::array::Destroy<nfs::array::Vtables_67d050>);
NFS_DIAGNOSTIC_CODE(0x0067ebe0, nfs::array::Destroy<nfs::array::Vtables_67d050>);
NFS_BIND_CODE(0x0067ebf0, nfs::array::Destroy<nfs::array::Vtables_67c8e0>);
NFS_DIAGNOSTIC_CODE(0x0067ebf0, nfs::array::Destroy<nfs::array::Vtables_67c8e0>);
NFS_BIND_CODE(0x0067ec00, nfs::array::Destroy<nfs::array::Vtables_67ca30>);
NFS_DIAGNOSTIC_CODE(0x0067ec00, nfs::array::Destroy<nfs::array::Vtables_67ca30>);
NFS_BIND_CODE(0x0067ec10, nfs::array::Destroy<nfs::array::Vtables_67cdb0>);
NFS_DIAGNOSTIC_CODE(0x0067ec10, nfs::array::Destroy<nfs::array::Vtables_67cdb0>);
NFS_BIND_CODE(0x0067eea0, nfs::array::Destroy<nfs::array::Vtables_67d2e0>);
NFS_DIAGNOSTIC_CODE(0x0067eea0, nfs::array::Destroy<nfs::array::Vtables_67d2e0>);
NFS_BIND_CODE(0x0067f5f0, nfs::array::Destroy<nfs::array::Vtables_67d430>);
NFS_DIAGNOSTIC_CODE(0x0067f5f0, nfs::array::Destroy<nfs::array::Vtables_67d430>);
NFS_BIND_CODE(0x006806b0, nfs::array::Destroy<nfs::array::Vtables_67cb10>);
NFS_DIAGNOSTIC_CODE(0x006806b0, nfs::array::Destroy<nfs::array::Vtables_67cb10>);
NFS_BIND_CODE(0x006806c0, nfs::array::Destroy<nfs::array::Vtables_67cf70>);
NFS_DIAGNOSTIC_CODE(0x006806c0, nfs::array::Destroy<nfs::array::Vtables_67cf70>);
NFS_BIND_CODE(0x006806d0, nfs::array::Destroy<nfs::array::Vtables_67cd40>);
NFS_DIAGNOSTIC_CODE(0x006806d0, nfs::array::Destroy<nfs::array::Vtables_67cd40>);
NFS_BIND_CODE(0x006806e0, nfs::array::Destroy<nfs::array::Vtables_67cc60>);
NFS_DIAGNOSTIC_CODE(0x006806e0, nfs::array::Destroy<nfs::array::Vtables_67cc60>);
NFS_BIND_CODE(0x006806f0, nfs::array::Destroy<nfs::array::Vtables_67ccd0>);
NFS_DIAGNOSTIC_CODE(0x006806f0, nfs::array::Destroy<nfs::array::Vtables_67ccd0>);
NFS_BIND_CODE(0x00680700, nfs::array::Destroy<nfs::array::Vtables_67c9c0>);
NFS_DIAGNOSTIC_CODE(0x00680700, nfs::array::Destroy<nfs::array::Vtables_67c9c0>);
NFS_BIND_CODE(0x00680710, nfs::array::Destroy<nfs::array::Vtables_67c950>);
NFS_DIAGNOSTIC_CODE(0x00680710, nfs::array::Destroy<nfs::array::Vtables_67c950>);
NFS_BIND_CODE(0x00680720, nfs::array::Destroy<nfs::array::Vtables_67cfe0>);
NFS_DIAGNOSTIC_CODE(0x00680720, nfs::array::Destroy<nfs::array::Vtables_67cfe0>);
NFS_BIND_CODE(0x00680730, nfs::array::Destroy<nfs::array::Vtables_67cb80>);
NFS_DIAGNOSTIC_CODE(0x00680730, nfs::array::Destroy<nfs::array::Vtables_67cb80>);
NFS_BIND_CODE(0x00680740, nfs::array::Destroy<nfs::array::Vtables_67caa0>);
NFS_DIAGNOSTIC_CODE(0x00680740, nfs::array::Destroy<nfs::array::Vtables_67caa0>);
NFS_BIND_CODE(0x00680750, nfs::array::Destroy<nfs::array::Vtables_67ce20>);
NFS_DIAGNOSTIC_CODE(0x00680750, nfs::array::Destroy<nfs::array::Vtables_67ce20>);
NFS_BIND_CODE(0x00680760, nfs::array::Destroy<nfs::array::Vtables_67ce90>);
NFS_DIAGNOSTIC_CODE(0x00680760, nfs::array::Destroy<nfs::array::Vtables_67ce90>);
NFS_BIND_CODE(0x00680770, nfs::array::Destroy<nfs::array::Vtables_67d0c0>);
NFS_DIAGNOSTIC_CODE(0x00680770, nfs::array::Destroy<nfs::array::Vtables_67d0c0>);
NFS_BIND_CODE(0x00680780, nfs::array::Destroy<nfs::array::Vtables_67cbf0>);
NFS_DIAGNOSTIC_CODE(0x00680780, nfs::array::Destroy<nfs::array::Vtables_67cbf0>);
NFS_BIND_CODE(0x00680790, nfs::array::Destroy<nfs::array::Vtables_67cf00>);
NFS_DIAGNOSTIC_CODE(0x00680790, nfs::array::Destroy<nfs::array::Vtables_67cf00>);
NFS_BIND_CODE(0x006807a0, nfs::array::Destroy<nfs::array::Vtables_67d050>);
NFS_DIAGNOSTIC_CODE(0x006807a0, nfs::array::Destroy<nfs::array::Vtables_67d050>);
NFS_BIND_CODE(0x006807b0, nfs::array::Destroy<nfs::array::Vtables_67c8e0>);
NFS_DIAGNOSTIC_CODE(0x006807b0, nfs::array::Destroy<nfs::array::Vtables_67c8e0>);
NFS_BIND_CODE(0x006807c0, nfs::array::Destroy<nfs::array::Vtables_67ca30>);
NFS_DIAGNOSTIC_CODE(0x006807c0, nfs::array::Destroy<nfs::array::Vtables_67ca30>);
NFS_BIND_CODE(0x006807d0, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x006807d0, nfs::array::Destroy<nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x006807e0, nfs::array::Destroy<nfs::array::Vtables_67cdb0>);
NFS_DIAGNOSTIC_CODE(0x006807e0, nfs::array::Destroy<nfs::array::Vtables_67cdb0>);
NFS_BIND_CODE(0x00680ae0, nfs::array::Destroy<nfs::array::Vtables_67d430>);
NFS_DIAGNOSTIC_CODE(0x00680ae0, nfs::array::Destroy<nfs::array::Vtables_67d430>);
NFS_BIND_CODE(0x007591b0, nfs::array::Destroy<nfs::array::Vtables_758890>);
NFS_DIAGNOSTIC_CODE(0x007591b0, nfs::array::Destroy<nfs::array::Vtables_758890>);
NFS_BIND_CODE(0x0075ae00, nfs::array::Destroy<nfs::array::Vtables_758890>);
NFS_DIAGNOSTIC_CODE(0x0075ae00, nfs::array::Destroy<nfs::array::Vtables_758890>);
NFS_BIND_CODE(0x0077cc40, nfs::array::Destroy<nfs::array::Vtables_77c490>);
NFS_DIAGNOSTIC_CODE(0x0077cc40, nfs::array::Destroy<nfs::array::Vtables_77c490>);
NFS_BIND_CODE(0x0077d240, nfs::array::Destroy<nfs::array::Vtables_77c490>);
NFS_DIAGNOSTIC_CODE(0x0077d240, nfs::array::Destroy<nfs::array::Vtables_77c490>);

// Static-teardown thunks: `mov ecx,OBJ; jmp Destroy<...>` — the object is a
// fixed global, the body is the instantiation above.
namespace nfs::array {

// The binders at 0x0088E050.. reach a Destroy instantiation through a copy of
// its thunk: mov ecx with a static object, then a jump. The relay is
// noinline so that the stores do not fold base+4..+0xc into absolute
// literals the original nowhere contains, and
// make consts would ask about every one of the ninety.
template <class T>
__attribute__((noinline)) void DestroyAt(unsigned base) {
    Destroy<T>(reinterpret_cast<void*>(base));
}
void Bind_88e050() { DestroyAt<Vtables_480940>(::nfs::camera::CameraDirectorRegistryAddress()); }
void Bind_88e070() { DestroyAt<Vtables_4809b0>(NFS_AT(bss_00911314)); }
void Bind_88e1b0() { DestroyAt<Vtables_4c8f80>(NFS_ADDR(::nfs::audio::PlayerCarSoundRegistry())); }
void Bind_88e1c0() { DestroyAt<Vtables_4c8ff0>(NFS_ADDR(::nfs::audio::HelicopterSoundRegistry())); }
void Bind_88e1d0() { DestroyAt<Vtables_4c92b0>(NFS_ADDR(::nfs::audio::CarSoundConnectionRegistry())); }
void Bind_88e1e0() { DestroyAt<Vtables_4c9320>(NFS_AT(bss_00913ED0)); }
void Bind_88e330() { DestroyAt<Vtables_4f43f0>(NFS_ADDR(::nfs::audio::ProximitySoundSources())); }
void Bind_88e5f0() {
    auto& registry = ::nfs::message::ActionQueueRegistry::Current();
    registry.ReleaseOverflow();
    DestroyAt<Vtables_6434f0>(reinterpret_cast<unsigned>(&registry));
}
void Bind_88e600() {
    ::nfs::message::detail::eventClientDecompressionStorage.ReleaseClientOverflow();
    DestroyAt<Vtables_643590>(reinterpret_cast<unsigned>(&::nfs::message::EventClientRegistry()));
}
void Bind_88e830() { DestroyAt<Vtables_67cb10>(NFS_AT(impactObjectRegistry)); }
void Bind_88e840() {
    DestroyAt<Vtables_67cf70>(reinterpret_cast<unsigned>(&::nfs::sim::SmackablePhysicsBindings()));
}
void Bind_88e850() { DestroyAt<Vtables_67cd40>(NFS_AT(triggerBodyRegistry)); }
void Bind_88e860() { DestroyAt<Vtables_67cc60>(NFS_AT(bss_0092D368)); }
void Bind_88e870() { DestroyAt<Vtables_67ccd0>(NFS_AT(bss_0092D5F8)); }
void Bind_88e880() { DestroyAt<Vtables_67cfe0>(::nfs::sim::RegisteredInterfaceIndices::Address(3u * ::nfs::sim::kInterfaceIndexStride)); }
void Bind_88e890() { DestroyAt<Vtables_67cb80>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kFrontendPlayerIndexOffset)); }
void Bind_88e8a0() { DestroyAt<Vtables_67caa0>(NFS_AT(worldModelRegistry)); }
void Bind_88e8b0() { DestroyAt<Vtables_67ce20>(NFS_AT(pursuitParticipantRegistry)); }
void Bind_88e8c0() { DestroyAt<Vtables_67ce90>(NFS_AT(roadBlockRegistry)); }
void Bind_88e8d0() { DestroyAt<Vtables_67d0c0>(NFS_AT(loadReceiverRegistry)); }
void Bind_88e8e0() { DestroyAt<Vtables_67cbf0>(NFS_AT(vehicleCacheMembershipRegistry)); }
void Bind_88e8f0() {
    DestroyAt<Vtables_67cf00>(reinterpret_cast<unsigned>(&::nfs::ai::TrafficObservers()));
}
void Bind_88e900() { DestroyAt<Vtables_67d050>(NFS_AT(bss_0092FE50)); }
void Bind_88e910() {
    DestroyAt<Vtables_67c8e0>(::nfs::sim::kBoundInterfaceRegistryHeader.Address());
}
void Bind_88e920() { DestroyAt<Vtables_67ca30>(NFS_AT(activityIdRegistry)); }
void Bind_88e930() { DestroyAt<Vtables_643590>(NFS_AT(carModelIdRegistry)); }
void Bind_88e940() { DestroyAt<Vtables_67cdb0>(NFS_AT(pursuitCauseIdRegistry)); }
void Bind_88e960() { DestroyAt<Vtables_67d430>(NFS_AT(vehicleBroadphaseRegistry)); }
void Bind_88ee90() {
    DestroyAt<Vtables_758890>(reinterpret_cast<unsigned>(&::nfs::world::RenderViewListeners().descriptor));
}
void Bind_88ef20() {
    DestroyAt<Vtables_77c490>(
        reinterpret_cast<unsigned>(&::nfs::world::WorldColliderRegistry().descriptor));
}
}  // namespace nfs::array

// Биндеры второй волны: mov ecx + jmp в копию тунка Destroy.
NFS_BIND_CODE(0x0088e050, nfs::array::Bind_88e050);
NFS_DIAGNOSTIC_CODE(0x0088e050, nfs::array::Bind_88e050);
NFS_BIND_CODE(0x0088e070, nfs::array::Bind_88e070);
NFS_DIAGNOSTIC_CODE(0x0088e070, nfs::array::Bind_88e070);
NFS_BIND_CODE(0x0088e1b0, nfs::array::Bind_88e1b0);
NFS_DIAGNOSTIC_CODE(0x0088e1b0, nfs::array::Bind_88e1b0);
NFS_BIND_CODE(0x0088e1c0, nfs::array::Bind_88e1c0);
NFS_DIAGNOSTIC_CODE(0x0088e1c0, nfs::array::Bind_88e1c0);
NFS_BIND_CODE(0x0088e1d0, nfs::array::Bind_88e1d0);
NFS_DIAGNOSTIC_CODE(0x0088e1d0, nfs::array::Bind_88e1d0);
NFS_BIND_CODE(0x0088e1e0, nfs::array::Bind_88e1e0);
NFS_DIAGNOSTIC_CODE(0x0088e1e0, nfs::array::Bind_88e1e0);
NFS_BIND_CODE(0x0088e330, nfs::array::Bind_88e330);
NFS_DIAGNOSTIC_CODE(0x0088e330, nfs::array::Bind_88e330);
NFS_BIND_CODE(0x0088e5f0, nfs::array::Bind_88e5f0);
NFS_DIAGNOSTIC_CODE(0x0088e5f0, nfs::array::Bind_88e5f0);
NFS_BIND_CODE(0x0088e600, nfs::array::Bind_88e600);
NFS_DIAGNOSTIC_CODE(0x0088e600, nfs::array::Bind_88e600);
NFS_BIND_CODE(0x0088e830, nfs::array::Bind_88e830);
NFS_DIAGNOSTIC_CODE(0x0088e830, nfs::array::Bind_88e830);
NFS_BIND_CODE(0x0088e840, nfs::array::Bind_88e840);
NFS_DIAGNOSTIC_CODE(0x0088e840, nfs::array::Bind_88e840);
NFS_BIND_CODE(0x0088e850, nfs::array::Bind_88e850);
NFS_DIAGNOSTIC_CODE(0x0088e850, nfs::array::Bind_88e850);
NFS_BIND_CODE(0x0088e860, nfs::array::Bind_88e860);
NFS_DIAGNOSTIC_CODE(0x0088e860, nfs::array::Bind_88e860);
NFS_BIND_CODE(0x0088e870, nfs::array::Bind_88e870);
NFS_DIAGNOSTIC_CODE(0x0088e870, nfs::array::Bind_88e870);
NFS_BIND_CODE(0x0088e880, nfs::array::Bind_88e880);
NFS_DIAGNOSTIC_CODE(0x0088e880, nfs::array::Bind_88e880);
NFS_BIND_CODE(0x0088e890, nfs::array::Bind_88e890);
NFS_DIAGNOSTIC_CODE(0x0088e890, nfs::array::Bind_88e890);
NFS_BIND_CODE(0x0088e8a0, nfs::array::Bind_88e8a0);
NFS_DIAGNOSTIC_CODE(0x0088e8a0, nfs::array::Bind_88e8a0);
NFS_BIND_CODE(0x0088e8b0, nfs::array::Bind_88e8b0);
NFS_DIAGNOSTIC_CODE(0x0088e8b0, nfs::array::Bind_88e8b0);
NFS_BIND_CODE(0x0088e8c0, nfs::array::Bind_88e8c0);
NFS_DIAGNOSTIC_CODE(0x0088e8c0, nfs::array::Bind_88e8c0);
NFS_BIND_CODE(0x0088e8d0, nfs::array::Bind_88e8d0);
NFS_DIAGNOSTIC_CODE(0x0088e8d0, nfs::array::Bind_88e8d0);
NFS_BIND_CODE(0x0088e8e0, nfs::array::Bind_88e8e0);
NFS_DIAGNOSTIC_CODE(0x0088e8e0, nfs::array::Bind_88e8e0);
NFS_BIND_CODE(0x0088e8f0, nfs::array::Bind_88e8f0);
NFS_DIAGNOSTIC_CODE(0x0088e8f0, nfs::array::Bind_88e8f0);
NFS_BIND_CODE(0x0088e900, nfs::array::Bind_88e900);
NFS_DIAGNOSTIC_CODE(0x0088e900, nfs::array::Bind_88e900);
NFS_BIND_CODE(0x0088e910, nfs::array::Bind_88e910);
NFS_DIAGNOSTIC_CODE(0x0088e910, nfs::array::Bind_88e910);
NFS_BIND_CODE(0x0088e920, nfs::array::Bind_88e920);
NFS_DIAGNOSTIC_CODE(0x0088e920, nfs::array::Bind_88e920);
NFS_BIND_CODE(0x0088e930, nfs::array::Bind_88e930);
NFS_DIAGNOSTIC_CODE(0x0088e930, nfs::array::Bind_88e930);
NFS_BIND_CODE(0x0088e940, nfs::array::Bind_88e940);
NFS_DIAGNOSTIC_CODE(0x0088e940, nfs::array::Bind_88e940);
NFS_BIND_CODE(0x0088e960, nfs::array::Bind_88e960);
NFS_DIAGNOSTIC_CODE(0x0088e960, nfs::array::Bind_88e960);
NFS_BIND_CODE(0x0088ee90, nfs::array::Bind_88ee90);
NFS_DIAGNOSTIC_CODE(0x0088ee90, nfs::array::Bind_88ee90);
NFS_BIND_CODE(0x0088ef20, nfs::array::Bind_88ef20);
NFS_DIAGNOSTIC_CODE(0x0088ef20, nfs::array::Bind_88ef20);

// Scalar deletion uses the same array policy as ordinary destruction.
NFS_BIND_CODE(0x0042ce50, nfs::array::DeleteArrayStorage<0x0042ce50, nfs::array::Vtables_42c990>);
NFS_DIAGNOSTIC_CODE(0x0042ce50, nfs::array::DeleteArrayStorage<0x0042ce50, nfs::array::Vtables_42c990>);
NFS_BIND_CODE(0x0042cef0, nfs::array::DeleteArrayStorage<0x0042cef0, nfs::array::Vtables_42cbf0>);
NFS_DIAGNOSTIC_CODE(0x0042cef0, nfs::array::DeleteArrayStorage<0x0042cef0, nfs::array::Vtables_42cbf0>);
NFS_BIND_CODE(0x0042cf10, nfs::array::DeleteArrayStorage<0x0042cf10, nfs::array::Vtables_42cc70>);
NFS_DIAGNOSTIC_CODE(0x0042cf10, nfs::array::DeleteArrayStorage<0x0042cf10, nfs::array::Vtables_42cc70>);
NFS_BIND_CODE(0x0042e550, nfs::array::DeleteArrayStorage<0x0042e550, nfs::array::Vtables_42c990>);
NFS_DIAGNOSTIC_CODE(0x0042e550, nfs::array::DeleteArrayStorage<0x0042e550, nfs::array::Vtables_42c990>);
NFS_BIND_CODE(0x00430990, nfs::array::DeleteArrayStorage<0x00430990, nfs::array::Vtables_42c990>);
NFS_DIAGNOSTIC_CODE(0x00430990, nfs::array::DeleteArrayStorage<0x00430990, nfs::array::Vtables_42c990>);
NFS_BIND_CODE(0x00480a50, nfs::array::DeleteArrayStorage<0x00480a50, nfs::array::Vtables_480940>);
NFS_DIAGNOSTIC_CODE(0x00480a50, nfs::array::DeleteArrayStorage<0x00480a50, nfs::array::Vtables_480940>);
NFS_BIND_CODE(0x00480a90, nfs::array::DeleteArrayStorage<0x00480a90, nfs::array::Vtables_4809b0>);
NFS_DIAGNOSTIC_CODE(0x00480a90, nfs::array::DeleteArrayStorage<0x00480a90, nfs::array::Vtables_4809b0>);
NFS_BIND_CODE(0x00480f70, nfs::array::DeleteArrayStorage<0x00480f70, nfs::array::Vtables_480940>);
NFS_DIAGNOSTIC_CODE(0x00480f70, nfs::array::DeleteArrayStorage<0x00480f70, nfs::array::Vtables_480940>);
NFS_BIND_CODE(0x00483fd0, nfs::array::DeleteArrayStorage<0x00483fd0, nfs::array::Vtables_4809b0>);
NFS_DIAGNOSTIC_CODE(0x00483fd0, nfs::array::DeleteArrayStorage<0x00483fd0, nfs::array::Vtables_4809b0>);
NFS_BIND_CODE(0x00484120, nfs::array::DeleteArrayStorage<0x00484120, nfs::array::Vtables_480940>);
NFS_DIAGNOSTIC_CODE(0x00484120, nfs::array::DeleteArrayStorage<0x00484120, nfs::array::Vtables_480940>);
NFS_BIND_CODE(0x00484b30, nfs::array::DeleteArrayStorage<0x00484b30, nfs::array::Vtables_4809b0>);
NFS_DIAGNOSTIC_CODE(0x00484b30, nfs::array::DeleteArrayStorage<0x00484b30, nfs::array::Vtables_4809b0>);
NFS_BIND_CODE(0x004c6640, nfs::array::DeleteArrayStorage<0x004c6640, nfs::array::Vtables_4c6540>);
NFS_DIAGNOSTIC_CODE(0x004c6640, nfs::array::DeleteArrayStorage<0x004c6640, nfs::array::Vtables_4c6540>);
NFS_BIND_CODE(0x004c93b0, nfs::array::DeleteArrayStorage<0x004c93b0, nfs::array::Vtables_4c8f80>);
NFS_DIAGNOSTIC_CODE(0x004c93b0, nfs::array::DeleteArrayStorage<0x004c93b0, nfs::array::Vtables_4c8f80>);
NFS_BIND_CODE(0x004c93f0, nfs::array::DeleteArrayStorage<0x004c93f0, nfs::array::Vtables_4c8ff0>);
NFS_DIAGNOSTIC_CODE(0x004c93f0, nfs::array::DeleteArrayStorage<0x004c93f0, nfs::array::Vtables_4c8ff0>);
NFS_BIND_CODE(0x004c9430, nfs::array::DeleteArrayStorage<0x004c9430, nfs::array::Vtables_4c9240>);
NFS_DIAGNOSTIC_CODE(0x004c9430, nfs::array::DeleteArrayStorage<0x004c9430, nfs::array::Vtables_4c9240>);
NFS_BIND_CODE(0x004c9470, nfs::array::DeleteArrayStorage<0x004c9470, nfs::array::Vtables_4c92b0>);
NFS_DIAGNOSTIC_CODE(0x004c9470, nfs::array::DeleteArrayStorage<0x004c9470, nfs::array::Vtables_4c92b0>);
NFS_BIND_CODE(0x004c94d0, nfs::array::DeleteArrayStorage<0x004c94d0, nfs::array::Vtables_4c9320>);
NFS_DIAGNOSTIC_CODE(0x004c94d0, nfs::array::DeleteArrayStorage<0x004c94d0, nfs::array::Vtables_4c9320>);
NFS_BIND_CODE(0x004cb970, nfs::array::DeleteArrayStorage<0x004cb970, nfs::array::Vtables_4c8f80>);
NFS_DIAGNOSTIC_CODE(0x004cb970, nfs::array::DeleteArrayStorage<0x004cb970, nfs::array::Vtables_4c8f80>);
NFS_BIND_CODE(0x004cb990, nfs::array::DeleteArrayStorage<0x004cb990, nfs::array::Vtables_4c8ff0>);
NFS_DIAGNOSTIC_CODE(0x004cb990, nfs::array::DeleteArrayStorage<0x004cb990, nfs::array::Vtables_4c8ff0>);
NFS_BIND_CODE(0x004cb9b0, nfs::array::DeleteArrayStorage<0x004cb9b0, nfs::array::Vtables_4c92b0>);
NFS_DIAGNOSTIC_CODE(0x004cb9b0, nfs::array::DeleteArrayStorage<0x004cb9b0, nfs::array::Vtables_4c92b0>);
NFS_BIND_CODE(0x004cb9d0, nfs::array::DeleteArrayStorage<0x004cb9d0, nfs::array::Vtables_4c9320>);
NFS_DIAGNOSTIC_CODE(0x004cb9d0, nfs::array::DeleteArrayStorage<0x004cb9d0, nfs::array::Vtables_4c9320>);
NFS_BIND_CODE(0x004cb9f0, nfs::array::DeleteArrayStorage<0x004cb9f0, nfs::array::Vtables_4c9240>);
NFS_DIAGNOSTIC_CODE(0x004cb9f0, nfs::array::DeleteArrayStorage<0x004cb9f0, nfs::array::Vtables_4c9240>);
NFS_BIND_CODE(0x004ccc50, nfs::array::DeleteArrayStorage<0x004ccc50, nfs::array::Vtables_4c8f80>);
NFS_DIAGNOSTIC_CODE(0x004ccc50, nfs::array::DeleteArrayStorage<0x004ccc50, nfs::array::Vtables_4c8f80>);
NFS_BIND_CODE(0x004ccc70, nfs::array::DeleteArrayStorage<0x004ccc70, nfs::array::Vtables_4c8ff0>);
NFS_DIAGNOSTIC_CODE(0x004ccc70, nfs::array::DeleteArrayStorage<0x004ccc70, nfs::array::Vtables_4c8ff0>);
NFS_BIND_CODE(0x004ccc90, nfs::array::DeleteArrayStorage<0x004ccc90, nfs::array::Vtables_4c92b0>);
NFS_DIAGNOSTIC_CODE(0x004ccc90, nfs::array::DeleteArrayStorage<0x004ccc90, nfs::array::Vtables_4c92b0>);
NFS_BIND_CODE(0x004cccb0, nfs::array::DeleteArrayStorage<0x004cccb0, nfs::array::Vtables_4c9320>);
NFS_DIAGNOSTIC_CODE(0x004cccb0, nfs::array::DeleteArrayStorage<0x004cccb0, nfs::array::Vtables_4c9320>);
NFS_BIND_CODE(0x004cccd0, nfs::array::DeleteArrayStorage<0x004cccd0, nfs::array::Vtables_4c9240>);
NFS_DIAGNOSTIC_CODE(0x004cccd0, nfs::array::DeleteArrayStorage<0x004cccd0, nfs::array::Vtables_4c9240>);
NFS_BIND_CODE(0x004f4680, nfs::array::DeleteArrayStorage<0x004f4680, nfs::array::Vtables_4f43f0>);
NFS_DIAGNOSTIC_CODE(0x004f4680, nfs::array::DeleteArrayStorage<0x004f4680, nfs::array::Vtables_4f43f0>);
NFS_BIND_CODE(0x004f46a0, nfs::array::DeleteArrayStorage<0x004f46a0, nfs::array::Vtables_4f4460>);
NFS_DIAGNOSTIC_CODE(0x004f46a0, nfs::array::DeleteArrayStorage<0x004f46a0, nfs::array::Vtables_4f4460>);
NFS_BIND_CODE(0x004f46d0, nfs::array::DeleteArrayStorage<0x004f46d0, nfs::array::Vtables_4f44d0>);
NFS_DIAGNOSTIC_CODE(0x004f46d0, nfs::array::DeleteArrayStorage<0x004f46d0, nfs::array::Vtables_4f44d0>);
NFS_BIND_CODE(0x004f46f0, nfs::array::DeleteArrayStorage<0x004f46f0, nfs::array::Vtables_4f4540>);
NFS_DIAGNOSTIC_CODE(0x004f46f0, nfs::array::DeleteArrayStorage<0x004f46f0, nfs::array::Vtables_4f4540>);
NFS_BIND_CODE(0x004f4710, nfs::array::DeleteArrayStorage<0x004f4710, nfs::array::Vtables_4f45b0>);
NFS_DIAGNOSTIC_CODE(0x004f4710, nfs::array::DeleteArrayStorage<0x004f4710, nfs::array::Vtables_4f45b0>);
NFS_BIND_CODE(0x004f50c0, nfs::array::DeleteArrayStorage<0x004f50c0, nfs::array::Vtables_4f43f0>);
NFS_DIAGNOSTIC_CODE(0x004f50c0, nfs::array::DeleteArrayStorage<0x004f50c0, nfs::array::Vtables_4f43f0>);
NFS_BIND_CODE(0x004f7700, nfs::array::DeleteArrayStorage<0x004f7700, nfs::array::Vtables_4f43f0>);
NFS_DIAGNOSTIC_CODE(0x004f7700, nfs::array::DeleteArrayStorage<0x004f7700, nfs::array::Vtables_4f43f0>);
NFS_BIND_CODE(0x006436a0, nfs::array::DeleteArrayStorage<0x006436a0, nfs::array::Vtables_6434f0>);
NFS_DIAGNOSTIC_CODE(0x006436a0, nfs::array::DeleteArrayStorage<0x006436a0, nfs::array::Vtables_6434f0>);
NFS_BIND_CODE(0x006436e0, nfs::array::DeleteArrayStorage<0x006436e0, nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x006436e0, nfs::array::DeleteArrayStorage<0x006436e0, nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x00644720, nfs::array::DeleteArrayStorage<0x00644720, nfs::array::Vtables_6434f0>);
NFS_DIAGNOSTIC_CODE(0x00644720, nfs::array::DeleteArrayStorage<0x00644720, nfs::array::Vtables_6434f0>);
NFS_BIND_CODE(0x00644740, nfs::array::DeleteArrayStorage<0x00644740, nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x00644740, nfs::array::DeleteArrayStorage<0x00644740, nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x00645130, nfs::array::DeleteArrayStorage<0x00645130, nfs::array::Vtables_6434f0>);
NFS_DIAGNOSTIC_CODE(0x00645130, nfs::array::DeleteArrayStorage<0x00645130, nfs::array::Vtables_6434f0>);
NFS_BIND_CODE(0x00645150, nfs::array::DeleteArrayStorage<0x00645150, nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x00645150, nfs::array::DeleteArrayStorage<0x00645150, nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x0067d4c0, nfs::array::DeleteArrayStorage<0x0067d4c0, nfs::array::Vtables_67c8e0>);
NFS_DIAGNOSTIC_CODE(0x0067d4c0, nfs::array::DeleteArrayStorage<0x0067d4c0, nfs::array::Vtables_67c8e0>);
NFS_BIND_CODE(0x0067d4e0, nfs::array::DeleteArrayStorage<0x0067d4e0, nfs::array::Vtables_67c950>);
NFS_DIAGNOSTIC_CODE(0x0067d4e0, nfs::array::DeleteArrayStorage<0x0067d4e0, nfs::array::Vtables_67c950>);
NFS_BIND_CODE(0x0067d500, nfs::array::DeleteArrayStorage<0x0067d500, nfs::array::Vtables_67c9c0>);
NFS_DIAGNOSTIC_CODE(0x0067d500, nfs::array::DeleteArrayStorage<0x0067d500, nfs::array::Vtables_67c9c0>);
NFS_BIND_CODE(0x0067d540, nfs::array::DeleteArrayStorage<0x0067d540, nfs::array::Vtables_67ca30>);
NFS_DIAGNOSTIC_CODE(0x0067d540, nfs::array::DeleteArrayStorage<0x0067d540, nfs::array::Vtables_67ca30>);
NFS_BIND_CODE(0x0067d580, nfs::array::DeleteArrayStorage<0x0067d580, nfs::array::Vtables_67caa0>);
NFS_DIAGNOSTIC_CODE(0x0067d580, nfs::array::DeleteArrayStorage<0x0067d580, nfs::array::Vtables_67caa0>);
NFS_BIND_CODE(0x0067d5c0, nfs::array::DeleteArrayStorage<0x0067d5c0, nfs::array::Vtables_67cb10>);
NFS_DIAGNOSTIC_CODE(0x0067d5c0, nfs::array::DeleteArrayStorage<0x0067d5c0, nfs::array::Vtables_67cb10>);
NFS_BIND_CODE(0x0067d600, nfs::array::DeleteArrayStorage<0x0067d600, nfs::array::Vtables_67cb80>);
NFS_DIAGNOSTIC_CODE(0x0067d600, nfs::array::DeleteArrayStorage<0x0067d600, nfs::array::Vtables_67cb80>);
NFS_BIND_CODE(0x0067d640, nfs::array::DeleteArrayStorage<0x0067d640, nfs::array::Vtables_67cbf0>);
NFS_DIAGNOSTIC_CODE(0x0067d640, nfs::array::DeleteArrayStorage<0x0067d640, nfs::array::Vtables_67cbf0>);
NFS_BIND_CODE(0x0067d680, nfs::array::DeleteArrayStorage<0x0067d680, nfs::array::Vtables_67cc60>);
NFS_DIAGNOSTIC_CODE(0x0067d680, nfs::array::DeleteArrayStorage<0x0067d680, nfs::array::Vtables_67cc60>);
NFS_BIND_CODE(0x0067d6c0, nfs::array::DeleteArrayStorage<0x0067d6c0, nfs::array::Vtables_67ccd0>);
NFS_DIAGNOSTIC_CODE(0x0067d6c0, nfs::array::DeleteArrayStorage<0x0067d6c0, nfs::array::Vtables_67ccd0>);
NFS_BIND_CODE(0x0067d700, nfs::array::DeleteArrayStorage<0x0067d700, nfs::array::Vtables_67cd40>);
NFS_DIAGNOSTIC_CODE(0x0067d700, nfs::array::DeleteArrayStorage<0x0067d700, nfs::array::Vtables_67cd40>);
NFS_BIND_CODE(0x0067d740, nfs::array::DeleteArrayStorage<0x0067d740, nfs::array::Vtables_67cdb0>);
NFS_DIAGNOSTIC_CODE(0x0067d740, nfs::array::DeleteArrayStorage<0x0067d740, nfs::array::Vtables_67cdb0>);
NFS_BIND_CODE(0x0067d780, nfs::array::DeleteArrayStorage<0x0067d780, nfs::array::Vtables_67ce20>);
NFS_DIAGNOSTIC_CODE(0x0067d780, nfs::array::DeleteArrayStorage<0x0067d780, nfs::array::Vtables_67ce20>);
NFS_BIND_CODE(0x0067d7c0, nfs::array::DeleteArrayStorage<0x0067d7c0, nfs::array::Vtables_67ce90>);
NFS_DIAGNOSTIC_CODE(0x0067d7c0, nfs::array::DeleteArrayStorage<0x0067d7c0, nfs::array::Vtables_67ce90>);
NFS_BIND_CODE(0x0067d800, nfs::array::DeleteArrayStorage<0x0067d800, nfs::array::Vtables_67cf00>);
NFS_DIAGNOSTIC_CODE(0x0067d800, nfs::array::DeleteArrayStorage<0x0067d800, nfs::array::Vtables_67cf00>);
NFS_BIND_CODE(0x0067d840, nfs::array::DeleteArrayStorage<0x0067d840, nfs::array::Vtables_67cf70>);
NFS_DIAGNOSTIC_CODE(0x0067d840, nfs::array::DeleteArrayStorage<0x0067d840, nfs::array::Vtables_67cf70>);
NFS_BIND_CODE(0x0067d880, nfs::array::DeleteArrayStorage<0x0067d880, nfs::array::Vtables_67cfe0>);
NFS_DIAGNOSTIC_CODE(0x0067d880, nfs::array::DeleteArrayStorage<0x0067d880, nfs::array::Vtables_67cfe0>);
NFS_BIND_CODE(0x0067d8c0, nfs::array::DeleteArrayStorage<0x0067d8c0, nfs::array::Vtables_67d050>);
NFS_DIAGNOSTIC_CODE(0x0067d8c0, nfs::array::DeleteArrayStorage<0x0067d8c0, nfs::array::Vtables_67d050>);
NFS_BIND_CODE(0x0067d900, nfs::array::DeleteArrayStorage<0x0067d900, nfs::array::Vtables_67d0c0>);
NFS_DIAGNOSTIC_CODE(0x0067d900, nfs::array::DeleteArrayStorage<0x0067d900, nfs::array::Vtables_67d0c0>);
NFS_BIND_CODE(0x0067d940, nfs::array::DeleteArrayStorage<0x0067d940, nfs::array::Vtables_67d150>);
NFS_DIAGNOSTIC_CODE(0x0067d940, nfs::array::DeleteArrayStorage<0x0067d940, nfs::array::Vtables_67d150>);
NFS_BIND_CODE(0x0067d980, nfs::array::DeleteArrayStorage<0x0067d980, nfs::array::Vtables_67d2e0>);
NFS_DIAGNOSTIC_CODE(0x0067d980, nfs::array::DeleteArrayStorage<0x0067d980, nfs::array::Vtables_67d2e0>);
NFS_BIND_CODE(0x0067d9f0, nfs::array::DeleteArrayStorage<0x0067d9f0, nfs::array::Vtables_67d430>);
NFS_DIAGNOSTIC_CODE(0x0067d9f0, nfs::array::DeleteArrayStorage<0x0067d9f0, nfs::array::Vtables_67d430>);
NFS_BIND_CODE(0x0067eeb0, nfs::array::DeleteArrayStorage<0x0067eeb0, nfs::array::Vtables_67d2e0>);
NFS_DIAGNOSTIC_CODE(0x0067eeb0, nfs::array::DeleteArrayStorage<0x0067eeb0, nfs::array::Vtables_67d2e0>);
NFS_BIND_CODE(0x006801e0, nfs::array::DeleteArrayStorage<0x006801e0, nfs::array::Vtables_67c8e0>);
NFS_DIAGNOSTIC_CODE(0x006801e0, nfs::array::DeleteArrayStorage<0x006801e0, nfs::array::Vtables_67c8e0>);
NFS_BIND_CODE(0x00680200, nfs::array::DeleteArrayStorage<0x00680200, nfs::array::Vtables_67ca30>);
NFS_DIAGNOSTIC_CODE(0x00680200, nfs::array::DeleteArrayStorage<0x00680200, nfs::array::Vtables_67ca30>);
NFS_BIND_CODE(0x00680220, nfs::array::DeleteArrayStorage<0x00680220, nfs::array::Vtables_67caa0>);
NFS_DIAGNOSTIC_CODE(0x00680220, nfs::array::DeleteArrayStorage<0x00680220, nfs::array::Vtables_67caa0>);
NFS_BIND_CODE(0x00680240, nfs::array::DeleteArrayStorage<0x00680240, nfs::array::Vtables_67cb10>);
NFS_DIAGNOSTIC_CODE(0x00680240, nfs::array::DeleteArrayStorage<0x00680240, nfs::array::Vtables_67cb10>);
NFS_BIND_CODE(0x00680260, nfs::array::DeleteArrayStorage<0x00680260, nfs::array::Vtables_67cb80>);
NFS_DIAGNOSTIC_CODE(0x00680260, nfs::array::DeleteArrayStorage<0x00680260, nfs::array::Vtables_67cb80>);
NFS_BIND_CODE(0x00680280, nfs::array::DeleteArrayStorage<0x00680280, nfs::array::Vtables_67cbf0>);
NFS_DIAGNOSTIC_CODE(0x00680280, nfs::array::DeleteArrayStorage<0x00680280, nfs::array::Vtables_67cbf0>);
NFS_BIND_CODE(0x006802a0, nfs::array::DeleteArrayStorage<0x006802a0, nfs::array::Vtables_67cc60>);
NFS_DIAGNOSTIC_CODE(0x006802a0, nfs::array::DeleteArrayStorage<0x006802a0, nfs::array::Vtables_67cc60>);
NFS_BIND_CODE(0x006802c0, nfs::array::DeleteArrayStorage<0x006802c0, nfs::array::Vtables_67ccd0>);
NFS_DIAGNOSTIC_CODE(0x006802c0, nfs::array::DeleteArrayStorage<0x006802c0, nfs::array::Vtables_67ccd0>);
NFS_BIND_CODE(0x006802e0, nfs::array::DeleteArrayStorage<0x006802e0, nfs::array::Vtables_67cd40>);
NFS_DIAGNOSTIC_CODE(0x006802e0, nfs::array::DeleteArrayStorage<0x006802e0, nfs::array::Vtables_67cd40>);
NFS_BIND_CODE(0x00680300, nfs::array::DeleteArrayStorage<0x00680300, nfs::array::Vtables_67cdb0>);
NFS_DIAGNOSTIC_CODE(0x00680300, nfs::array::DeleteArrayStorage<0x00680300, nfs::array::Vtables_67cdb0>);
NFS_BIND_CODE(0x00680320, nfs::array::DeleteArrayStorage<0x00680320, nfs::array::Vtables_67ce20>);
NFS_DIAGNOSTIC_CODE(0x00680320, nfs::array::DeleteArrayStorage<0x00680320, nfs::array::Vtables_67ce20>);
NFS_BIND_CODE(0x00680340, nfs::array::DeleteArrayStorage<0x00680340, nfs::array::Vtables_67ce90>);
NFS_DIAGNOSTIC_CODE(0x00680340, nfs::array::DeleteArrayStorage<0x00680340, nfs::array::Vtables_67ce90>);
NFS_BIND_CODE(0x00680360, nfs::array::DeleteArrayStorage<0x00680360, nfs::array::Vtables_67cf00>);
NFS_DIAGNOSTIC_CODE(0x00680360, nfs::array::DeleteArrayStorage<0x00680360, nfs::array::Vtables_67cf00>);
NFS_BIND_CODE(0x00680380, nfs::array::DeleteArrayStorage<0x00680380, nfs::array::Vtables_67cf70>);
NFS_DIAGNOSTIC_CODE(0x00680380, nfs::array::DeleteArrayStorage<0x00680380, nfs::array::Vtables_67cf70>);
NFS_BIND_CODE(0x006803a0, nfs::array::DeleteArrayStorage<0x006803a0, nfs::array::Vtables_67cfe0>);
NFS_DIAGNOSTIC_CODE(0x006803a0, nfs::array::DeleteArrayStorage<0x006803a0, nfs::array::Vtables_67cfe0>);
NFS_BIND_CODE(0x006803c0, nfs::array::DeleteArrayStorage<0x006803c0, nfs::array::Vtables_67d050>);
NFS_DIAGNOSTIC_CODE(0x006803c0, nfs::array::DeleteArrayStorage<0x006803c0, nfs::array::Vtables_67d050>);
NFS_BIND_CODE(0x006803e0, nfs::array::DeleteArrayStorage<0x006803e0, nfs::array::Vtables_67d0c0>);
NFS_DIAGNOSTIC_CODE(0x006803e0, nfs::array::DeleteArrayStorage<0x006803e0, nfs::array::Vtables_67d0c0>);
NFS_BIND_CODE(0x00680400, nfs::array::DeleteArrayStorage<0x00680400, nfs::array::Vtables_67d150>);
NFS_DIAGNOSTIC_CODE(0x00680400, nfs::array::DeleteArrayStorage<0x00680400, nfs::array::Vtables_67d150>);
NFS_BIND_CODE(0x00680420, nfs::array::DeleteArrayStorage<0x00680420, nfs::array::Vtables_67d430>);
NFS_DIAGNOSTIC_CODE(0x00680420, nfs::array::DeleteArrayStorage<0x00680420, nfs::array::Vtables_67d430>);
NFS_BIND_CODE(0x00680440, nfs::array::DeleteArrayStorage<0x00680440, nfs::array::Vtables_67c950>);
NFS_DIAGNOSTIC_CODE(0x00680440, nfs::array::DeleteArrayStorage<0x00680440, nfs::array::Vtables_67c950>);
NFS_BIND_CODE(0x00680460, nfs::array::DeleteArrayStorage<0x00680460, nfs::array::Vtables_67c9c0>);
NFS_DIAGNOSTIC_CODE(0x00680460, nfs::array::DeleteArrayStorage<0x00680460, nfs::array::Vtables_67c9c0>);
NFS_BIND_CODE(0x00680d30, nfs::array::DeleteArrayStorage<0x00680d30, nfs::array::Vtables_67c8e0>);
NFS_DIAGNOSTIC_CODE(0x00680d30, nfs::array::DeleteArrayStorage<0x00680d30, nfs::array::Vtables_67c8e0>);
NFS_BIND_CODE(0x00680d50, nfs::array::DeleteArrayStorage<0x00680d50, nfs::array::Vtables_67ca30>);
NFS_DIAGNOSTIC_CODE(0x00680d50, nfs::array::DeleteArrayStorage<0x00680d50, nfs::array::Vtables_67ca30>);
NFS_BIND_CODE(0x00680d70, nfs::array::DeleteArrayStorage<0x00680d70, nfs::array::Vtables_643590>);
NFS_DIAGNOSTIC_CODE(0x00680d70, nfs::array::DeleteArrayStorage<0x00680d70, nfs::array::Vtables_643590>);
NFS_BIND_CODE(0x00680d90, nfs::array::DeleteArrayStorage<0x00680d90, nfs::array::Vtables_67caa0>);
NFS_DIAGNOSTIC_CODE(0x00680d90, nfs::array::DeleteArrayStorage<0x00680d90, nfs::array::Vtables_67caa0>);
NFS_BIND_CODE(0x00680db0, nfs::array::DeleteArrayStorage<0x00680db0, nfs::array::Vtables_67cb10>);
NFS_DIAGNOSTIC_CODE(0x00680db0, nfs::array::DeleteArrayStorage<0x00680db0, nfs::array::Vtables_67cb10>);
NFS_BIND_CODE(0x00680dd0, nfs::array::DeleteArrayStorage<0x00680dd0, nfs::array::Vtables_67cb80>);
NFS_DIAGNOSTIC_CODE(0x00680dd0, nfs::array::DeleteArrayStorage<0x00680dd0, nfs::array::Vtables_67cb80>);
NFS_BIND_CODE(0x00680df0, nfs::array::DeleteArrayStorage<0x00680df0, nfs::array::Vtables_67cbf0>);
NFS_DIAGNOSTIC_CODE(0x00680df0, nfs::array::DeleteArrayStorage<0x00680df0, nfs::array::Vtables_67cbf0>);
NFS_BIND_CODE(0x00680e10, nfs::array::DeleteArrayStorage<0x00680e10, nfs::array::Vtables_67cc60>);
NFS_DIAGNOSTIC_CODE(0x00680e10, nfs::array::DeleteArrayStorage<0x00680e10, nfs::array::Vtables_67cc60>);
NFS_BIND_CODE(0x00680e30, nfs::array::DeleteArrayStorage<0x00680e30, nfs::array::Vtables_67ccd0>);
NFS_DIAGNOSTIC_CODE(0x00680e30, nfs::array::DeleteArrayStorage<0x00680e30, nfs::array::Vtables_67ccd0>);
NFS_BIND_CODE(0x00680e50, nfs::array::DeleteArrayStorage<0x00680e50, nfs::array::Vtables_67cd40>);
NFS_DIAGNOSTIC_CODE(0x00680e50, nfs::array::DeleteArrayStorage<0x00680e50, nfs::array::Vtables_67cd40>);
NFS_BIND_CODE(0x00680e70, nfs::array::DeleteArrayStorage<0x00680e70, nfs::array::Vtables_67cdb0>);
NFS_DIAGNOSTIC_CODE(0x00680e70, nfs::array::DeleteArrayStorage<0x00680e70, nfs::array::Vtables_67cdb0>);
NFS_BIND_CODE(0x00680e90, nfs::array::DeleteArrayStorage<0x00680e90, nfs::array::Vtables_67ce20>);
NFS_DIAGNOSTIC_CODE(0x00680e90, nfs::array::DeleteArrayStorage<0x00680e90, nfs::array::Vtables_67ce20>);
NFS_BIND_CODE(0x00680eb0, nfs::array::DeleteArrayStorage<0x00680eb0, nfs::array::Vtables_67ce90>);
NFS_DIAGNOSTIC_CODE(0x00680eb0, nfs::array::DeleteArrayStorage<0x00680eb0, nfs::array::Vtables_67ce90>);
NFS_BIND_CODE(0x00680ed0, nfs::array::DeleteArrayStorage<0x00680ed0, nfs::array::Vtables_67cf00>);
NFS_DIAGNOSTIC_CODE(0x00680ed0, nfs::array::DeleteArrayStorage<0x00680ed0, nfs::array::Vtables_67cf00>);
NFS_BIND_CODE(0x00680ef0, nfs::array::DeleteArrayStorage<0x00680ef0, nfs::array::Vtables_67cf70>);
NFS_DIAGNOSTIC_CODE(0x00680ef0, nfs::array::DeleteArrayStorage<0x00680ef0, nfs::array::Vtables_67cf70>);
NFS_BIND_CODE(0x00680f10, nfs::array::DeleteArrayStorage<0x00680f10, nfs::array::Vtables_67cfe0>);
NFS_DIAGNOSTIC_CODE(0x00680f10, nfs::array::DeleteArrayStorage<0x00680f10, nfs::array::Vtables_67cfe0>);
NFS_BIND_CODE(0x00680f30, nfs::array::DeleteArrayStorage<0x00680f30, nfs::array::Vtables_67d050>);
NFS_DIAGNOSTIC_CODE(0x00680f30, nfs::array::DeleteArrayStorage<0x00680f30, nfs::array::Vtables_67d050>);
NFS_BIND_CODE(0x00680f50, nfs::array::DeleteArrayStorage<0x00680f50, nfs::array::Vtables_67d0c0>);
NFS_DIAGNOSTIC_CODE(0x00680f50, nfs::array::DeleteArrayStorage<0x00680f50, nfs::array::Vtables_67d0c0>);
NFS_BIND_CODE(0x00680f70, nfs::array::DeleteArrayStorage<0x00680f70, nfs::array::Vtables_67d430>);
NFS_DIAGNOSTIC_CODE(0x00680f70, nfs::array::DeleteArrayStorage<0x00680f70, nfs::array::Vtables_67d430>);
NFS_BIND_CODE(0x00680f90, nfs::array::DeleteArrayStorage<0x00680f90, nfs::array::Vtables_67c950>);
NFS_DIAGNOSTIC_CODE(0x00680f90, nfs::array::DeleteArrayStorage<0x00680f90, nfs::array::Vtables_67c950>);
NFS_BIND_CODE(0x00680fb0, nfs::array::DeleteArrayStorage<0x00680fb0, nfs::array::Vtables_67c9c0>);
NFS_DIAGNOSTIC_CODE(0x00680fb0, nfs::array::DeleteArrayStorage<0x00680fb0, nfs::array::Vtables_67c9c0>);
NFS_BIND_CODE(0x0070b480, nfs::array::DeleteArrayStorage<0x0070b480, nfs::array::Vtables_70af00>);
NFS_DIAGNOSTIC_CODE(0x0070b480, nfs::array::DeleteArrayStorage<0x0070b480, nfs::array::Vtables_70af00>);
NFS_BIND_CODE(0x0070b4c0, nfs::array::DeleteArrayStorage<0x0070b4c0, nfs::array::Vtables_70b1a0>);
NFS_DIAGNOSTIC_CODE(0x0070b4c0, nfs::array::DeleteArrayStorage<0x0070b4c0, nfs::array::Vtables_70b1a0>);
NFS_BIND_CODE(0x007589d0, nfs::array::DeleteArrayStorage<0x007589d0, nfs::array::Vtables_758890>);
NFS_DIAGNOSTIC_CODE(0x007589d0, nfs::array::DeleteArrayStorage<0x007589d0, nfs::array::Vtables_758890>);
NFS_BIND_CODE(0x0075a9e0, nfs::array::DeleteArrayStorage<0x0075a9e0, nfs::array::Vtables_758890>);
NFS_DIAGNOSTIC_CODE(0x0075a9e0, nfs::array::DeleteArrayStorage<0x0075a9e0, nfs::array::Vtables_758890>);
NFS_BIND_CODE(0x0075c480, nfs::array::DeleteArrayStorage<0x0075c480, nfs::array::Vtables_758890>);
NFS_DIAGNOSTIC_CODE(0x0075c480, nfs::array::DeleteArrayStorage<0x0075c480, nfs::array::Vtables_758890>);
NFS_BIND_CODE(0x0077c640, nfs::array::DeleteArrayStorage<0x0077c640, nfs::array::Vtables_77c490>);
NFS_DIAGNOSTIC_CODE(0x0077c640, nfs::array::DeleteArrayStorage<0x0077c640, nfs::array::Vtables_77c490>);
NFS_BIND_CODE(0x0077cfa0, nfs::array::DeleteArrayStorage<0x0077cfa0, nfs::array::Vtables_77c490>);
NFS_DIAGNOSTIC_CODE(0x0077cfa0, nfs::array::DeleteArrayStorage<0x0077cfa0, nfs::array::Vtables_77c490>);
NFS_BIND_CODE(0x0077d380, nfs::array::DeleteArrayStorage<0x0077d380, nfs::array::Vtables_77c490>);
NFS_DIAGNOSTIC_CODE(0x0077d380, nfs::array::DeleteArrayStorage<0x0077d380, nfs::array::Vtables_77c490>);
