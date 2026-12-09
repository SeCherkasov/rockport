#include "game/render/postprocess/motion_blur_permission.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
__attribute__((noipa, force_align_arg_pointer))
unsigned ICEManager::SetPlaybackNamesIncoming(
    ICEManager* self, const volatile ICEPlaybackNames* actual) {
    const unsigned group = ::nfs::str::Hash(actual->group);
    // Native captures actual S8 after Hash, before publishing group60. The
    // destination may alias that incoming cell or the text's first byte.
    const char* const heldText = actual->text;
    self->playbackGroup = group;
    const unsigned copyReply = reinterpret_cast<unsigned>(
        ::nfs::str::CopyN(self->playbackName, heldText, 13u));
    // Both stores are BYTE-width. Inspect the held source after CopyN and the
    // forced terminator, not the copied destination or the current S8 cell.
    *reinterpret_cast<volatile unsigned char*>(&self->nameTerminator) = 0;
    const unsigned char first =
        *reinterpret_cast<const volatile unsigned char*>(heldText);
    static_cast<volatile unsigned char&>(::nfs::render::NISMotionBlurPermission()) =
        static_cast<unsigned char>(first == 0);
    // MOV AL,[EDI] keeps the upper 24 physical bits returned by CopyN.
    return (copyReply & 0xffffff00u) | first;
}

unsigned ICEManager::SetPlaybackNames(const char* group, const char* text) {
    const volatile ICEPlaybackNames actual{group, text};
    return SetPlaybackNamesIncoming(this, &actual);
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL ICEManager::SetPlaybackNamesEntry(
    ICEManager*, const char*, const char*) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %c[body]\n\taddl $8,%%esp\n\t"
                 "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $8"
                 : : [body] "i"(&ICEManager::SetPlaybackNamesIncoming)
                 : "memory");
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046e2d0, nfs::camera::ICEManager::SetPlaybackNamesEntry);
NFS_DIAGNOSTIC_CODE(0x0046e2d0, nfs::camera::ICEManager::SetPlaybackNamesEntry);
