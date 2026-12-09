#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/legacy/subtitler.h"
#include "game/frontend/text/subtitle_detail.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); unsigned HashSeeded(const char*, unsigned); }
namespace nfs::frontend {
unsigned SubTitler::CurrentTextKey() const {
    const unsigned index = cursor;
    const unsigned base = reinterpret_cast<unsigned>(block);
    return reinterpret_cast<const volatile SubtitleRecord*>(base + index * 8u)->textKey;
}
unsigned SubTitler::SelectScript(void* widget, unsigned key, unsigned incoming) {
    if (widget == nullptr) return incoming;
    void* const script = static_cast<FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(key));
    if (script == nullptr) return 0;
    const unsigned reply = subtitle_detail::MakeCurrent(widget, script);
    *reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned>(script) + 0x10u) = 0;
    return reply;
}
unsigned SubTitler::ShowPlainCaption(unsigned hash) {
    const bool named = hash != 0x001a20bau && str::Compare(
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        reinterpret_cast<const char*>(FindOrFallback(hash))) != 0;
    if (named) {
        const unsigned current = CurrentTextKey();
        subtitle_detail::PublishText(primaryText, current);
        unsigned first = 0, second = 0;
        subtitle_detail::ReadCoordinates(primaryText, &first, &second);
        return subtitle_detail::SetSecondCoordinate(anchor, second);
    }
    void* const heldAnchor = anchor;
    unsigned first = 0, second = 0;
    subtitle_detail::ReadCoordinates(heldAnchor, &first, &second);
    subtitle_detail::SetCoordinates(heldAnchor, first, 0x45bb8000u);
    return static_cast<unsigned>(FEString::Format(primaryText,
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel))));
}
unsigned SubTitler::ShowSeededCaption(void* volatile& widget, const char* suffix) {
    const unsigned hash = str::HashSeeded(suffix, CurrentTextKey());
    const unsigned known = subtitle_detail::KnownText(hash);
    if (static_cast<unsigned char>(known) == 0) return known;
    const unsigned reply = subtitle_detail::PublishText(widget, hash);
    return SelectScript(widget, 0xbcbf0306u, reply);
}
unsigned SubTitler::ShowTutorialCaption() {
    SelectScript(primaryText, 0x0016a259u, 0);
    SelectScript(secondaryText, 0x0016a259u, 0);
    ShowSeededCaption(primaryText, reinterpret_cast<const char*>(NFS_AT(rdata_0089E3EC)));
    return ShowSeededCaption(secondaryText, reinterpret_cast<const char*>(NFS_AT(rdata_0089E3E8)));
}
unsigned SubTitler::ClearTutorialCaptions() {
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    const unsigned holder = *reinterpret_cast<volatile unsigned*>(registry) + 0xd8u;
    if (holder == 0) return 0;
    void* node = *reinterpret_cast<void* volatile*>(holder + 8u);
    unsigned reply = holder;
    while (node != nullptr) {
        void* const engine = *reinterpret_cast<void* volatile*>(registry);
        reply = subtitle_detail::QueueClear(engine, node);
        node = *reinterpret_cast<void* volatile*>(reinterpret_cast<unsigned>(node) + 4u);
    }
    return reply;
}
unsigned SubTitler::Settle() {
    const unsigned char heldTutorial = tutorial;
    const unsigned heldBlock = reinterpret_cast<unsigned>(block);
    const unsigned heldCursor = cursor;
    const unsigned hash = reinterpret_cast<const volatile SubtitleRecord*>(
        heldBlock + heldCursor * 8u)->textKey;
    if (heldTutorial == 0) return ShowPlainCaption(hash);
    if (hash == 0x001a20bau) return ClearTutorialCaptions();
    return ShowTutorialCaption();
}
}  // namespace nfs::frontend
