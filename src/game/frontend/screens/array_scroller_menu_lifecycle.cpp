#include "game/frontend/screens/arrayscrollermenu.h"

#include "core/hook.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

void ArrayScrollerMenu::InitializeContents(
    void* setup, unsigned stride, unsigned count, unsigned style) {
    reinterpret_cast<BaseScreen*>(this)->Initialize(setup);
    auto* const scroller = reinterpret_cast<ArrayScroller*>(
        reinterpret_cast<unsigned char*>(this) + 0x2c);
    // The setup name is read after the base constructor has returned.
    scroller->Initialize(At<const char*>(setup, 0), stride, count,
                         static_cast<char>(style));
}

void ArrayScrollerMenu::PublishTables() {
    void* const scroller = reinterpret_cast<unsigned char*>(this) + 0x2c;
    At<unsigned>(scroller, 0) = NFS_AT(rdata_0089D204, 0xc);
    field_0 = NFS_AT(rdata_0089D204, 0x18);
}

// ArrayScrollerMenu::ArrayScrollerMenu, 0x005938A0, 111 bytes:
// ECX storage, four stack words, full self reply, RET 0x10.
ArrayScrollerMenu* NFS_THISCALL ArrayScrollerMenu::Initialize(
    void* storage, void* setup, unsigned stride, unsigned count, unsigned style) {
    auto* const menu = static_cast<ArrayScrollerMenu*>(storage);
    menu->InitializeContents(setup, stride, count, style);
    menu->PublishTables();
    return menu;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005938a0, nfs::frontend::ArrayScrollerMenu::Initialize);
NFS_DIAGNOSTIC_CODE(0x005938a0, nfs::frontend::ArrayScrollerMenu::Initialize);
