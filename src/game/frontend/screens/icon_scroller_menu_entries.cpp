#include "game/frontend/screens/icon_scroller_menu.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructScrollBar_59b8a0(
    void* self, const char* screen, const char* master, void* prefix,
    const char* region, void* width) {
    static_cast<IconScroller*>(self)->InitializeArguments(
        screen, master, prefix, region, width);
    return self;
}
void* NFS_THISCALL Construct_59bc40(void* self, unsigned setup) {
    static_cast<IconScrollerMenu*>(self)->Initialize(reinterpret_cast<void*>(setup));
    return self;
}
unsigned NFS_THISCALL IconScrollerMenu::DestroyStorage(IconScrollerMenu* menu) {
    return menu->Destroy();
}

IconScrollerMenu* NFS_THISCALL IconScrollerMenu::DeleteStorage(IconScrollerMenu*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyStorage, &memory::runtime::Release);
}
int NFS_THISCALL Handle_573810(void* self, unsigned key, int fallback) {
    return static_cast<IconScrollerMenu*>(self)->FilterAction(key, fallback);
}
void NFS_THISCALL IconScrollerMenu_RememberMessage_573840(
    void* self, unsigned message, unsigned first, unsigned second, unsigned third) {
    static_cast<IconScrollerMenu*>(self)->RememberMessageArguments(
        message, first, second, third);
}
void NFS_THISCALL Refresh_573870(void* self) {
    static_cast<IconScrollerMenu*>(self)->Refresh();
}
void* NFS_THISCALL AppendThenSetField_573960(void* self, void* item) {
    return static_cast<IconScrollerMenu*>(self)->AppendOptionArgument(item);
}
void NFS_THISCALL HandleListPageMessage_587d30(
    void* self, unsigned message, void* first, unsigned second, unsigned third) {
    static_cast<IconScrollerMenu*>(self)->HandleMessageArguments(
        message, first, second, third);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059b8a0, nfs::frontend::ConstructScrollBar_59b8a0);
NFS_DIAGNOSTIC_CODE(0x0059b8a0, nfs::frontend::ConstructScrollBar_59b8a0);
NFS_BIND_CODE(0x0059bc40, nfs::frontend::Construct_59bc40);
NFS_DIAGNOSTIC_CODE(0x0059bc40, nfs::frontend::Construct_59bc40);
NFS_BIND_CODE(0x00544dd0, nfs::frontend::IconScrollerMenu::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x00544dd0, nfs::frontend::IconScrollerMenu::DestroyStorage);
NFS_BIND_CODE(0x00544e30, nfs::frontend::IconScrollerMenu::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x00544e30, nfs::frontend::IconScrollerMenu::DeleteStorage);
NFS_BIND_CODE(0x00573810, nfs::frontend::Handle_573810);
NFS_DIAGNOSTIC_CODE(0x00573810, nfs::frontend::Handle_573810);
NFS_BIND_CODE(0x00573840, nfs::frontend::IconScrollerMenu_RememberMessage_573840);
NFS_DIAGNOSTIC_CODE(0x00573840, nfs::frontend::IconScrollerMenu_RememberMessage_573840);
NFS_BIND_CODE(0x00573870, nfs::frontend::Refresh_573870);
NFS_DIAGNOSTIC_CODE(0x00573870, nfs::frontend::Refresh_573870);
NFS_BIND_CODE(0x00573960, nfs::frontend::AppendThenSetField_573960);
NFS_DIAGNOSTIC_CODE(0x00573960, nfs::frontend::AppendThenSetField_573960);
NFS_BIND_CODE(0x00587d30, nfs::frontend::HandleListPageMessage_587d30);
NFS_DIAGNOSTIC_CODE(0x00587d30, nfs::frontend::HandleListPageMessage_587d30);
NFS_BIND_CODE(0x0058f060, nfs::frontend::HandleListPageMessage_587d30);
NFS_DIAGNOSTIC_CODE(0x0058f060, nfs::frontend::HandleListPageMessage_587d30);
