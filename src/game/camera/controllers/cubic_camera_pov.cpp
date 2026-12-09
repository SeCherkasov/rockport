#include "game/camera/controllers/cubiccameramover.h"

#include "core/hook.h"

namespace nfs::camera {
namespace {
bool IsOutsidePov(unsigned state) {
    return state == 2 || state == 3 || state == 4 || state == 6 || state == 5;
}
}  // namespace

unsigned CubicCameraMover::OutsidePov() const {
    return IsOutsidePov(currentPov) ? 1u : 0u;
}

unsigned CubicCameraMover::RenderCarPov() const {
    const unsigned state = currentPov;
    if (state == 2 || state == 3 || state == 4) {
        return 1;
    }
    if (state == 1) {
        return settledPov == 0 ? 1u : 0u;
    }
    return state == 6 || state == 5 ? 1u : 0u;
}

unsigned CubicCameraMover::InCarPov() const {
    const unsigned state = currentPov;
    return state == 1 && settledPov == 0 ? 1u : 0u;
}

unsigned CubicCameraMover::RequestPovTypeBorrowed(CubicCameraMover* self,
                                               const volatile unsigned& actualNext) {
    const unsigned current = self->currentPov;
    const unsigned next = actualNext;
    if (next == current) {
        return current;
    }
    const unsigned changed = IsOutsidePov(current) && IsOutsidePov(next) ? 0u : 1u;
    const unsigned char pending = self->povTransitionPending;
    self->povTransitionPending = static_cast<unsigned char>(pending | changed);
    self->requestedPov = next;
    return changed;
}

unsigned CubicCameraMover::RequestPovType(unsigned next) {
    return RequestPovTypeBorrowed(this, next);
}

unsigned NFS_THISCALL CubicCameraMover::OutsidePovEntry(CubicCameraMover* self) {
    return self->OutsidePov();
}

unsigned NFS_THISCALL CubicCameraMover::RenderCarPovEntry(CubicCameraMover* self) {
    return self->RenderCarPov();
}

unsigned NFS_THISCALL CubicCameraMover::InCarPovEntry(CubicCameraMover* self) {
    return self->InCarPov();
}

// Borrow the original S4 home without reading it before currentPov. The
// bridge calls an ordinary C++ operation on an aligned outgoing packet.
#if defined(__i386__)
unsigned NFS_THISCALL CubicCameraMover::RequestPovTypeEntry(CubicCameraMover*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5, -8\n\t"
        "movl %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp), %%edx\n\t"
        "andl $-16, %%esp\n\t"
        "subl $8, %%esp\n\t"
        "pushl %%edx\n\t"
        "pushl %%ecx\n\t"
        "call %P[operation]\n\t"
        "movl %%ebp, %%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4, 4\n\t"
        "ret $4"
        :
        : [operation] "i" (&CubicCameraMover::RequestPovTypeBorrowed)
        : "eax", "ecx", "edx", "cc", "memory");
}
#else
unsigned NFS_THISCALL CubicCameraMover::RequestPovTypeEntry(CubicCameraMover* self, unsigned next) {
    return self->RequestPovType(next);
}
#endif
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046AF70, nfs::camera::CubicCameraMover::InCarPovEntry);
NFS_DIAGNOSTIC_CODE(0x0046AF70, nfs::camera::CubicCameraMover::InCarPovEntry);
NFS_BIND_CODE(0x0046AFA0, nfs::camera::CubicCameraMover::OutsidePovEntry);
NFS_DIAGNOSTIC_CODE(0x0046AFA0, nfs::camera::CubicCameraMover::OutsidePovEntry);
NFS_BIND_CODE(0x0046AFD0, nfs::camera::CubicCameraMover::RenderCarPovEntry);
NFS_DIAGNOSTIC_CODE(0x0046AFD0, nfs::camera::CubicCameraMover::RenderCarPovEntry);
NFS_BIND_CODE(0x0046B050, nfs::camera::CubicCameraMover::RequestPovTypeEntry);
NFS_DIAGNOSTIC_CODE(0x0046B050, nfs::camera::CubicCameraMover::RequestPovTypeEntry);
