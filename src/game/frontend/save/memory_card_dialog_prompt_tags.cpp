#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void* engine, const char* name);
void* NFS_THISCALL FindByMatcher(void* collection, const void* key);

namespace {
// Only the fields read or written by the native prompt-tag operation.
struct __attribute__((may_alias)) PromptTagRecord {
    unsigned char unk_00[0x18];
    unsigned kind;
    unsigned flags;
    unsigned unk_20;
    unsigned tag;
};
static_assert(offsetof(PromptTagRecord, kind) == 0x18);
static_assert(offsetof(PromptTagRecord, flags) == 0x1c);
static_assert(offsetof(PromptTagRecord, tag) == 0x24);
}  // namespace

void* MemoryCardDialogScreen::RetagPromptRecord(unsigned key, unsigned tag) {
    const char* const package =
        static_cast<volatile MemoryCardDialogScreen*>(this)->keyboard.base.packageName;
    if (package == nullptr) {
        return nullptr;
    }
    void* const engine =
        *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    void* const collection = LookupName(engine, package);
    if (collection == nullptr) {
        return nullptr;
    }
    auto* const record = static_cast<volatile PromptTagRecord*>(
        FindByMatcher(collection, reinterpret_cast<const void*>(key)));
    if (record == nullptr) {
        return nullptr;
    }
    if (record->kind == 1u && record->tag != tag) {
        const unsigned flags = record->flags | 0x02400000u;
        record->tag = tag;
        record->flags = flags;
    }
    // Native preserves the found pointer even when the kind does not match.
    return const_cast<PromptTagRecord*>(record);
}

void* MemoryCardDialogScreen::SetPromptTagReply(unsigned tag) {
    // Materialize the held value before either lookup can invoke a callback.
    const volatile unsigned heldTag = tag;
    RetagPromptRecord(0x0d4f4069u, heldTag);
    return RetagPromptRecord(0xfac88427u, heldTag);
}

void MemoryCardDialogScreen::SetPromptTag(unsigned tag) {
    SetPromptTagReply(tag);
}
}  // namespace nfs::frontend
