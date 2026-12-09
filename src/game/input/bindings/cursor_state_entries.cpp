#include "game/input/bindings/cursor_state.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::input {

void NFS_THISCALL SampleCursorPosition_6c9b60(void* self) {
    static_cast<CursorState*>(self)->SamplePosition();
}

int NFS_THISCALL SamplePointer_6c9c80(void* self) {
    static_cast<CursorState*>(self)->SampleFrame();
    return 0;
}

int Initialise_888e60() {
    return CursorState::InitializeGlobal();
}

}  // namespace nfs::input

namespace nfs::sweep12 {

bool NFS_THISCALL HasPendingChange_c9d00(void* self) {
    return static_cast<const input::CursorState*>(self)->HasChanges();
}

}  // namespace nfs::sweep12

namespace nfs::dead {

void* NFS_THISCALL ClearAndSample_6d8070(void* self) {
    static_cast<input::CursorState*>(self)->Initialize();
    return self;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x006c9c80, nfs::input::SamplePointer_6c9c80);
NFS_DIAGNOSTIC_CODE(0x006c9c80, nfs::input::SamplePointer_6c9c80);
NFS_BIND_CODE(0x00888e60, nfs::input::Initialise_888e60);
NFS_DIAGNOSTIC_CODE(0x00888e60, nfs::input::Initialise_888e60);
NFS_BIND_CODE(0x006c9b60, nfs::input::SampleCursorPosition_6c9b60);
NFS_DIAGNOSTIC_CODE(0x006c9b60, nfs::input::SampleCursorPosition_6c9b60);
NFS_BIND_CODE(0x006c9d00, nfs::sweep12::HasPendingChange_c9d00);
NFS_DIAGNOSTIC_CODE(0x006c9d00, nfs::sweep12::HasPendingChange_c9d00);
NFS_BIND_CODE(0x006d8070, nfs::dead::ClearAndSample_6d8070);
NFS_DIAGNOSTIC_CODE(0x006d8070, nfs::dead::ClearAndSample_6d8070);
