#include "game/race/objects/gameplay_object_cursor.h"

#include "core/hook.h"
#include "game/race/objects/gameplay_object.h"

namespace nfs::race {
namespace cursor_entries {

enum class GameplayRing { Activities, Handlers };

template <GameplayRing Ring>
GameplayObject* ReadHead() {
    if constexpr (Ring == GameplayRing::Activities) {
        return GameplayObjectRegistry::ActivityHead();
    } else {
        return GameplayObjectRegistry::HandlerHead();
    }
}

unsigned ReadFilterBits(const volatile GameplayObject& node) {
    // The cursor tests the full WORD at +0x18, including its unnamed byte.
    using FilterWord = unsigned short __attribute__((may_alias));
    return *reinterpret_cast<const volatile FilterWord*>(&node.flags);
}

template <GameplayRing Ring>
unsigned NFS_THISCALL AdvanceCursorEntry(GameplayObjectCursor* cursor) {
    for (;;) {
        // Publish the link before comparing it with a fresh head. The flags
        // and a rejected node's link use separate reads of the cursor cell.
        const volatile GameplayObject* const current = cursor->current;
        GameplayObject* const next = current->next;
        cursor->current = next;
        if (next == ReadHead<Ring>()) {
            cursor->current = nullptr;
            return reinterpret_cast<unsigned>(next);
        }
        const unsigned flags = ReadFilterBits(*cursor->current);
        if ((cursor->mask & flags) != 0) {
            return flags;
        }
    }
}

template <GameplayRing Ring>
GameplayObjectCursor* NFS_THISCALL BeginCursorEntry(GameplayObjectCursor* cursor,
                                                   unsigned filter) {
    // Native loads and holds the incoming mask before touching the cursor.
    asm volatile("" : "+r"(filter) :: "memory");
    cursor->current = nullptr;
    cursor->mask = filter;
    GameplayObject* const head = ReadHead<Ring>();
    cursor->current = head;
    if (head != nullptr && (filter & ReadFilterBits(*head)) == 0) {
        (void)AdvanceCursorEntry<Ring>(cursor);
    }
    return cursor;
}

}  // namespace cursor_entries

using cursor_entries::AdvanceCursorEntry;
using cursor_entries::BeginCursorEntry;
using cursor_entries::GameplayRing;

void GameplayObjectCursor::BeginActivities(unsigned filter) {
    (void)BeginCursorEntry<GameplayRing::Activities>(this, filter);
}

void GameplayObjectCursor::BeginHandlers(unsigned filter) {
    (void)BeginCursorEntry<GameplayRing::Handlers>(this, filter);
}

unsigned GameplayObjectCursor::NextActivity() {
    return AdvanceCursorEntry<GameplayRing::Activities>(this);
}

void GameplayObjectCursor::NextHandler() {
    (void)AdvanceCursorEntry<GameplayRing::Handlers>(this);
}

// Saved gameplay's refusal path observes the activity step's EAX through
// this old void symbol. Keep both compatibility entries as ABI tail jumps.
__attribute__((naked, noinline)) void NFS_THISCALL Advance_5e1970(void*) {
    asm volatile("jmp %c0" :: "i"(&AdvanceCursorEntry<GameplayRing::Activities>) : "memory");
}

__attribute__((naked, noinline)) void NFS_THISCALL AdvanceToFlagged_5e1700(void*) {
    asm volatile("jmp %c0" :: "i"(&AdvanceCursorEntry<GameplayRing::Handlers>) : "memory");
}

NFS_BIND_CODE(0x005e7670, BeginCursorEntry<GameplayRing::Activities>);
NFS_DIAGNOSTIC_CODE(0x005e7670, BeginCursorEntry<GameplayRing::Activities>);
NFS_BIND_CODE(0x005e7440, BeginCursorEntry<GameplayRing::Handlers>);
NFS_DIAGNOSTIC_CODE(0x005e7440, BeginCursorEntry<GameplayRing::Handlers>);
NFS_BIND_CODE(0x005e1970, AdvanceCursorEntry<GameplayRing::Activities>);
NFS_DIAGNOSTIC_CODE(0x005e1970, AdvanceCursorEntry<GameplayRing::Activities>);
NFS_BIND_CODE(0x005e1700, AdvanceCursorEntry<GameplayRing::Handlers>);
NFS_DIAGNOSTIC_CODE(0x005e1700, AdvanceCursorEntry<GameplayRing::Handlers>);

}  // namespace nfs::race
