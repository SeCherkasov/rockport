#include "game/frontend/screens/trax_chyron_screen.h"

#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
TraxChyronScreen* TraxChyronScreen::Initialize(void* setup) {
    base.Initialize(setup);
    auto* const fields = static_cast<volatile TraxChyronScreen*>(this);
    fields->base.table = NFS_AT(rdata_008A15F4, 0xc);
    fields->refreshStamp = 0;
    return this;
}
TraxChyronScreen* NFS_THISCALL TraxChyronScreen::Retire(
    TraxChyronScreen* screen, unsigned) {
    static_cast<volatile TraxChyronScreen*>(screen)->base.table =
        NFS_AT(rdata_008A15F4, 0xc);
    screen->base.Destroy();
    return screen;
}

TraxChyronScreen* TraxChyronScreen::ConstructCurrentBorrowed(void* const volatile* setup) {
    auto* const screen = *reinterpret_cast<TraxChyronScreen* const volatile*>(NFS_AT(bss_0091CF2C));
    if (screen == nullptr) return nullptr;
    // Native58D62F reads original S4 only after the held-storage null gate.
    return screen->Initialize(*setup);
}
TraxChyronScreen* TraxChyronScreen::ConstructCurrent(void* setup) {
    return ConstructCurrentBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}
// Own unwind action8724D0 calls569C70, whose complete body is a bare RET.
// It releases nothing and does not destroy the incomplete BaseScreen.
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058d600, nfs::frontend::TraxChyronScreen::ConstructCurrent);
NFS_DIAGNOSTIC_CODE(0x0058d600, nfs::frontend::TraxChyronScreen::ConstructCurrent);

NFS_BIND_CODE(0x0058d5e0, nfs::frontend::TraxChyronScreen::Retire);
NFS_DIAGNOSTIC_CODE(0x0058d5e0, nfs::frontend::TraxChyronScreen::Retire);
