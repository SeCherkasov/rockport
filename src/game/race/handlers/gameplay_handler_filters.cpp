#include "game/race/handlers/gameplay_handler.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/message/events/chunk_handlers.h"

namespace nfs::race {
namespace {
using FilterCallback = message::chunk_handlers::FilterHandler;

// The variable payload begins immediately after this observed header.
struct __attribute__((may_alias)) FilterRecord {
    unsigned char sourceOffset;
    unsigned char targetOffset;
    unsigned char bytes;
    unsigned char resolved;
    FilterCallback* callback;
    unsigned id;
};
struct __attribute__((may_alias)) ListedFilter {
    unsigned unk_00;
    FilterRecord* record;
};
static_assert(offsetof(FilterRecord, callback) == 4);
static_assert(offsetof(FilterRecord, id) == 8);
static_assert(sizeof(FilterRecord) == 0xc);
static_assert(offsetof(ListedFilter, record) == 4);
static_assert(sizeof(ListedFilter) == 8);
}

bool GameplayHandler::MessagePassesFilters(void* target) {
    unsigned index = 0;
    while (index < attrib::ValueCount<0x56e1436du>(&object.attributes)) {
        const auto* const listed = static_cast<const volatile ListedFilter*>(
            object.attributes.ValuePointer(0x56e1436du, static_cast<int>(index)));
        if (listed != nullptr) {
            const unsigned unused = listed->unk_00;
            (void)unused;
            FilterRecord* const record = listed->record;
            auto& storage = *static_cast<volatile FilterRecord*>(record);
            if (storage.resolved == 0) {
                storage.callback = message::chunk_handlers::FindFilter(storage.id);
                storage.resolved = 1;
            }

            using Source = void* NFS_THISCALL(void*);
            void** const methods = *reinterpret_cast<void** volatile*>(target);
            void* const source = reinterpret_cast<Source*>(methods[4])(target);
            // The source callback may change all three bytes or the callback.
            const unsigned sourceOffset = storage.sourceOffset;
            const unsigned bytes = storage.bytes;
            const unsigned targetOffset = storage.targetOffset;
            CopyBlock(reinterpret_cast<unsigned char*>(record) + 0xc + targetOffset,
                      static_cast<unsigned char*>(source) + 0x10 + sourceOffset, bytes);

            unsigned char keep = 1;
            FilterCallback* const callback = storage.callback;
            if (callback != nullptr) {
                callback(target, 0, &record->id, 1, &keep);
            }
            void* mode = object.attributes.ValuePointer(0x0d038cfau, 0);
            if (mode == nullptr) {
                mode = attrib::DefaultValuePtr(1);
            }
            if (*static_cast<const volatile unsigned char*>(mode) != 0) {
                if (keep == 0) {
                    return false;
                }
            } else if (keep != 0) {
                return true;
            }
        }
        ++index;
    }
    // Native also returns true when an any-mode list is exhausted or empty.
    return true;
}

}  // namespace nfs::race
