#include "game/frontend/input/frontend_reference_height.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/widescreen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

void FrontendCursor::ReadPosition(float* first, float* second) {
    // Some callers borrow raw output words; keep the two stores in place.
    using OutputWord = float __attribute__((may_alias));
    *reinterpret_cast<OutputWord*>(first) =
        static_cast<float>(input::CursorState::Global().x) - widescreen::HudHalfWidth();
    *reinterpret_cast<OutputWord*>(second) =
        static_cast<float>(input::CursorState::Global().y) -
        ::nfs::frontend::FrontendReferenceHalfHeight();
}

// 0x00515990: FILD precedes the actual destination-cell read; FSTPS writes
// directly to that destination under the current control word, returning it.
float* FrontendCursor::ReadWheel(float*) {
    asm volatile("fildl %0\n\t"
                 "movl 4(%%esp), %%eax\n\t"
                 "fstps (%%eax)\n\tret\n\t"
                 : : "m"(input::CursorState::Global().wheel));
}

// 0x005159A0..0x00515B76: cdecl two words, AL result, bare RET. Borrow the
// original packet so a cleared button does not read either argument cell.
template <unsigned Sample>
bool FrontendCursor::IsInside(const float*, const float*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t" : : "i"(&FrontendCursor::TestFromCells<Sample>));
}

template bool FrontendCursor::IsInside<0>(const float*, const float*);
template bool FrontendCursor::IsInside<1>(const float*, const float*);
template bool FrontendCursor::IsInside<2>(const float*, const float*);
template bool FrontendCursor::IsInside<3>(const float*, const float*);
template bool FrontendCursor::IsInside<4>(const float*, const float*);
template bool FrontendCursor::IsInside<5>(const float*, const float*);

// 0x00516870: no receiver, one actual output cell, RET4. The body reads the
// cell only after converting X, then holds the destination for all three stores.
void FrontendCursor::WriteSnapshot(short*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $4\n\t" : : "i"(&FrontendCursor::WriteSnapshotFromCells));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00515960, nfs::frontend::FrontendCursor::ReadPosition);
NFS_DIAGNOSTIC_CODE(0x00515960, nfs::frontend::FrontendCursor::ReadPosition);
NFS_BIND_CODE(0x00515990, nfs::frontend::FrontendCursor::ReadWheel);
NFS_DIAGNOSTIC_CODE(0x00515990, nfs::frontend::FrontendCursor::ReadWheel);
NFS_BIND_CODE(0x005159a0, nfs::frontend::FrontendCursor::IsInside<0>);
NFS_DIAGNOSTIC_CODE(0x005159a0, nfs::frontend::FrontendCursor::IsInside<0>);
NFS_BIND_CODE(0x005159f0, nfs::frontend::FrontendCursor::IsInside<1>);
NFS_DIAGNOSTIC_CODE(0x005159f0, nfs::frontend::FrontendCursor::IsInside<1>);
NFS_BIND_CODE(0x00515a40, nfs::frontend::FrontendCursor::IsInside<2>);
NFS_DIAGNOSTIC_CODE(0x00515a40, nfs::frontend::FrontendCursor::IsInside<2>);
NFS_BIND_CODE(0x00515a90, nfs::frontend::FrontendCursor::IsInside<3>);
NFS_DIAGNOSTIC_CODE(0x00515a90, nfs::frontend::FrontendCursor::IsInside<3>);
NFS_BIND_CODE(0x00515ae0, nfs::frontend::FrontendCursor::IsInside<4>);
NFS_DIAGNOSTIC_CODE(0x00515ae0, nfs::frontend::FrontendCursor::IsInside<4>);
NFS_BIND_CODE(0x00515b30, nfs::frontend::FrontendCursor::IsInside<5>);
NFS_DIAGNOSTIC_CODE(0x00515b30, nfs::frontend::FrontendCursor::IsInside<5>);
NFS_BIND_CODE(0x00516870, nfs::frontend::FrontendCursor::WriteSnapshot);
NFS_DIAGNOSTIC_CODE(0x00516870, nfs::frontend::FrontendCursor::WriteSnapshot);
