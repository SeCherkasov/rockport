#include "game/frontend/online/player_search_detail.h"

namespace nfs::frontend {
using namespace player_search_detail;

void OnlinePlayerSearchScreen::StopCaretScript() {
    const char* const package = static_cast<volatile OnlinePlayerSearchScreen*>(this)->base.packageName;
    if (package == nullptr) {
        return;
    }
    void* const owner = LookupName(Engine(), package);
    if (owner == nullptr) {
        return;
    }
    auto* const node = static_cast<FEObject*>(FindByMatcher(owner, Pointer(0x6042a783u)));
    if (node == nullptr) {
        return;
    }
    void* const script = node->FindScript(Pointer(0x001ca7c0u));
    if (script != nullptr) {
        node->MakeScriptCurrent(script, 0);
        At<unsigned>(script, 0x10) = 0;
    }
}
void OnlinePlayerSearchScreen::ClearSearchLabel() {
    void* found = nullptr;
    const char* const package = static_cast<volatile OnlinePlayerSearchScreen*>(this)->base.packageName;
    if (package != nullptr) {
        void* const owner = LookupName(Engine(), package);
        if (owner != nullptr) {
            auto* const node = static_cast<FEObject*>(FindByMatcher(owner, Pointer(0x5b9d88b9u)));
            if (node != nullptr && static_cast<volatile FEObject*>(node)->kind == 2) {
                found = node;
            }
        }
    }
    // Native unconditionally uses the result, even when lookup failed. Keep
    // that raw address boundary opaque; adding a null guard changes behavior.
    unsigned address = reinterpret_cast<unsigned>(found);
    asm("" : "+r"(address));
    reinterpret_cast<FEWideString*>(address + 0x64u)->AssignNarrow(Empty());
    auto& flags = At<unsigned>(Pointer(address), offsetof(FEObject, flags));
    flags = flags | 0x400000u;
}
void OnlinePlayerSearchScreen::ResetInput() {
    StopCaretScript();
    // Package and engine are refreshed after script callbacks above.
    ClearSearchLabel();
}
void OnlinePlayerSearchScreen::BeginEditing() {
    const char* const label = reinterpret_cast<const char*>(FindOrFallback(0x22729437u));
    base.BeginTextInput(0x5b9d88b9u, 6, Empty(), reinterpret_cast<unsigned>(label), 12);
}
void OnlinePlayerSearchScreen::StoreEditedName() {
    const char* const editedName = base.GetEditedString();
    // Native 53f421 calls bStrCpy; it does not impose an extra 15-byte limit.
    str::Copy(SearchName(), editedName);
    static_cast<volatile OnlinePlayerSearchScreen*>(this)->edited = 1;
}
}  // namespace nfs::frontend
