#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/legacy/subtitler.h"
#include "game/frontend/text/subtitle_detail.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "game/text/game_language.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file { void* ReadWhole(const char*, int*, unsigned); }
namespace nfs::memory { void HeapFree(void*); }
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
SubTitler* SubTitler::Initialize() {
    cursor = 0;
    block = nullptr;
    primaryText = nullptr;
    secondaryText = nullptr;
    anchor = nullptr;
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CB1C)) = this;
    *reinterpret_cast<volatile unsigned*>(&field_14) = 0;
    *reinterpret_cast<volatile unsigned*>(&field_18) = 0;
    paused = 0;
    return this;
}
void SubTitler::ReleaseBlock() {
    void* const held = block;
    if (held != nullptr) {
        memory::HeapFree(held);
        block = nullptr;
    }
}
bool SubTitler::HasTerminator(const void* data, int length) {
    // Keep the accepted bounded-file policy of the former subtitle loader.
    if (length < 2) return false;
    const unsigned base = reinterpret_cast<unsigned>(data);
    const unsigned size = static_cast<unsigned>(length);
    unsigned offset = 0;
    while (size - offset >= 2u) {
        if (*reinterpret_cast<const unsigned short*>(base + offset) == 0xffffu)
            return true;
        if (size - offset < 8u) return false;
        offset += 8u;
    }
    return false;
}
void* SubTitler::FindWidget(const char* screen, unsigned key, bool textOnly) {
    if (screen == nullptr) return nullptr;
    void* const owner = LookupName(*reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)), screen);
    if (owner == nullptr) return nullptr;
    void* const widget = FindByMatcher(owner, reinterpret_cast<const void*>(key));
    if (widget != nullptr && textOnly &&
        *reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned>(widget) + 0x18u) != 2u)
        return nullptr;
    return widget;
}
unsigned SubTitler::ResetTextBinding(void* volatile& widget, void* initial) {
    FEString::Format(initial, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    const unsigned key = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_0089CC5C)));
    void* const held = widget;
    if (held == nullptr) return key;
    void* const script = static_cast<FEObject*>(held)->FindScript(reinterpret_cast<const void*>(key));
    if (script == nullptr) return 0;
    const unsigned reply = subtitle_detail::MakeCurrent(held, script);
    *reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned>(script) + 0x10u) = 0;
    return reply;
}
unsigned SubTitler::Load(const char* file, const char* screen) {
    const unsigned words[2] = {reinterpret_cast<unsigned>(file), reinterpret_cast<unsigned>(screen)};
    return LoadArguments(words);
}
unsigned SubTitler::LoadArguments(const volatile unsigned* words) {
    ReleaseBlock();
    const char* const heldFile = reinterpret_cast<const char*>(words[0]);
    if (heldFile == nullptr) return 0;
    char path[0x40];
    subtitle_detail::FormatPath(path, sizeof path,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CC68)), heldFile);
    int length = 0;
    void* const loaded = file::ReadWhole(path, &length, 0);
    if (loaded == nullptr) return 0;
    if (!HasTerminator(loaded, length)) {
        memory::HeapFree(loaded);
        return 0;
    }
    block = loaded;
    cursor = 0;
    *reinterpret_cast<volatile unsigned*>(&field_14) = 0;
    *reinterpret_cast<volatile unsigned*>(&field_18) = 0;
    // Native holds this late argument across all three independent lookups.
    const char* const screen = reinterpret_cast<const char*>(words[1]);
    primaryText = FindWidget(screen, 0x599b8442u, true);
    secondaryText = FindWidget(screen, 0x2e8da933u, true);
    void* const foundAnchor = FindWidget(screen, 0x8bd49bccu, false);
    void* const firstText = primaryText;
    anchor = foundAnchor;
    ResetTextBinding(primaryText, firstText);
    return ResetTextBinding(secondaryText, secondaryText);
}
unsigned SubTitler::OpenWhenEnabled(const char* file, const char* screen) {
    const unsigned words[2] = {reinterpret_cast<unsigned>(file), reinterpret_cast<unsigned>(screen)};
    return OpenArguments(words);
}
unsigned SubTitler::OpenArguments(const volatile unsigned* words) {
    const char* const heldFile = reinterpret_cast<const char*>(words[0]);
    MarkTutorial_517b30(this, heldFile);
    if (text::GameLanguage::Current() == 0 && tutorial == 0) return 0;
    const unsigned forwarded[2] = {reinterpret_cast<unsigned>(heldFile), words[1]};
    return LoadArguments(forwarded);
}
}  // namespace nfs::frontend
