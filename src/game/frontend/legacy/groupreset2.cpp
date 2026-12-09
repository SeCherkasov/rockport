#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/hook.h"
#include "core/original.h"

// zFe.obj: next to frontend/groupreset.cpp (0x0054F9A0). Nothing in the
// image refers to the body below.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0054FAF0, 14 bytes. 0x0054F9A0 on this, then the byte +0x68 cleared.
// Thiscall, `ret`.
void NFS_THISCALL ResetAndClear_54faf0(void* self) {
    static_cast<MemoryCardDialogScreen*>(self)->ResetChoiceGroups();
    At<unsigned char>(self, 0x68) = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054faf0, nfs::frontend::ResetAndClear_54faf0);
NFS_DIAGNOSTIC_CODE(0x0054faf0, nfs::frontend::ResetAndClear_54faf0);
