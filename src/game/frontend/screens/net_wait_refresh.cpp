#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/net_wait_screen.h"
#include "game/frontend/screens/base_screen.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
unsigned FindOrFallback(unsigned);
void NFS_THISCALL StoreName_56e380(void*, const char*);
template<unsigned Set, unsigned Clear> void NFS_THISCALL CopyName(void*, const char*);
namespace {
struct __attribute__((may_alias)) AddressEntry {
    unsigned char unknown00[0x10];
    unsigned value;
};
static_assert(offsetof(AddressEntry, value) == 0x10);
void* Engine() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
void* Names() {
    void* const settings = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    return static_cast<unsigned char*>(settings) + 0x134;
}
const char* Text(unsigned key) { return reinterpret_cast<const char*>(FindOrFallback(key)); }
}
void NetWaitScreen::ClearAddressEntry() {
    const char* const name = static_cast<volatile NetWaitScreen*>(this)->package;
    if (name == nullptr) return;
    void* const owner = LookupName(Engine(), name);
    if (owner == nullptr) return;
    void* const collection = FindByMatcher(owner, reinterpret_cast<const void*>(0x6042a783u));
    if (collection == nullptr) return;
    auto* const entry = static_cast<AddressEntry*>(static_cast<::nfs::frontend::FEObject*>(collection)->FindScript(reinterpret_cast<const void*>(0x001ca7c0u)));
    if (entry == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(collection)->MakeScriptCurrent(entry, 0);
    static_cast<volatile AddressEntry*>(entry)->value = 0;
}
void NetWaitScreen::PublishInitialNames() {
    // Each destination is held before localization, then fetched afresh for
    // the next independent name field after its predecessor's callback.
    void* names = Names();
    const char* text = Text(0xd9dc2f12u);
    StoreName_56e380(names, text);
    names = Names();
    text = Text(0xd9dc2f12u);
    CopyName<0xc0u, 0x84u>(names, text);
    names = Names();
    text = Text(0xd9dc2f12u);
    CopyName<0xd4u, 0x98u>(names, text);
}
void NetWaitScreen::RefreshPage() {
    ClearAddressEntry();
    const unsigned secondary = FindOrFallback(0x22729437u);
    const char* const primary = Text(0x818f0385u);
    reinterpret_cast<BaseScreen*>(this)->BeginTextInput(0x5b9d88b9u, 6, primary, secondary, 12);
    const char* const name = static_cast<volatile NetWaitScreen*>(this)->package;
    const char* const caption = Text(0x22729437u);
    FormatPackageText(const_cast<char*>(name), 0x42adb44cu, caption, 0x22729437u);
    PublishInitialNames();
}
} // namespace nfs::frontend
