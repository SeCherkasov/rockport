#include "game/frontend/screens/base_screen.h"
#include "game/memory/scalar_deleting_storage.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void* self, void* setup) {
    static_cast<BaseScreen*>(self)->Initialize(setup);
    return self;
}

void NFS_THISCALL AnnounceFour_572ed0(void* self) {
    static_cast<BaseScreen*>(self)->RefreshInputAnnouncements();
}

char* NFS_THISCALL GetEditedString_586550(void* self) {
    return static_cast<BaseScreen*>(self)->GetEditedString();
}

void NFS_THISCALL MenuScreen_FEngEndTextInput(void* self) {
    static_cast<BaseScreen*>(self)->EndTextInput();
}

void NFS_THISCALL OpenBox_5865e0(void* self, unsigned key, unsigned modeWord,
                               const char* text, unsigned unusedWord, int limit) {
    static_cast<BaseScreen*>(self)->BeginTextInput(
        key, modeWord, text, unusedWord, limit);
}

bool NFS_THISCALL MenuScreen_CheckKeyboard(void* self, unsigned key) {
    return static_cast<BaseScreen*>(self)->CheckKeyboard(key);
}

void* NFS_THISCALL JoinDialog_59b0a0(void* self, int result) {
    return static_cast<BaseScreen*>(self)->ShowJoinDialog(result);
}
// The sole native4 ingress; internal C++ callers use Destroy directly.
unsigned NFS_THISCALL BaseScreen::DestroyStorage(void* storage) {
    return static_cast<BaseScreen*>(storage)->Destroy();
}

BaseScreen* NFS_THISCALL BaseScreen::DeleteStorage(BaseScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyStorage, &memory::runtime::Release);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00586290, nfs::frontend::ConstructBaseScreen_586290);
NFS_DIAGNOSTIC_CODE(0x00586290, nfs::frontend::ConstructBaseScreen_586290);
NFS_BIND_CODE(0x00572360, nfs::frontend::BaseScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00572360, nfs::frontend::BaseScreen::DestroyStorage);
NFS_BIND_CODE(0x0078d9c0, nfs::frontend::BaseScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0078d9c0, nfs::frontend::BaseScreen::DestroyStorage);
NFS_BIND_CODE(0x00586490, nfs::frontend::BaseScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00586490, nfs::frontend::BaseScreen::DeleteStorage);
NFS_BIND_CODE(0x00572ed0, nfs::frontend::AnnounceFour_572ed0);
NFS_DIAGNOSTIC_CODE(0x00572ed0, nfs::frontend::AnnounceFour_572ed0);
NFS_BIND_CODE(0x00586550, nfs::frontend::GetEditedString_586550);
NFS_DIAGNOSTIC_CODE(0x00586550, nfs::frontend::GetEditedString_586550);
NFS_BIND_CODE(0x00586580, nfs::frontend::MenuScreen_FEngEndTextInput);
NFS_DIAGNOSTIC_CODE(0x00586580, nfs::frontend::MenuScreen_FEngEndTextInput);
NFS_BIND_CODE(0x005865e0, nfs::frontend::OpenBox_5865e0);
NFS_DIAGNOSTIC_CODE(0x005865e0, nfs::frontend::OpenBox_5865e0);
NFS_BIND_CODE(0x0059b2c0, nfs::frontend::MenuScreen_CheckKeyboard);
NFS_DIAGNOSTIC_CODE(0x0059b2c0, nfs::frontend::MenuScreen_CheckKeyboard);
NFS_BIND_CODE(0x0059b0a0, nfs::frontend::JoinDialog_59b0a0);
NFS_DIAGNOSTIC_CODE(0x0059b0a0, nfs::frontend::JoinDialog_59b0a0);

NFS_BIND_CODE(0x00791800,
    nfs::memory::DeleteOwnedStorage<0x00791800, &nfs::frontend::BaseScreen::DestroyStorage>);
NFS_DIAGNOSTIC_CODE(0x00791800,
    nfs::memory::DeleteOwnedStorage<0x00791800, &nfs::frontend::BaseScreen::DestroyStorage>);
