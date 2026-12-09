#include "game/race/activities/gameplay_activity.h"

#include "core/hook.h"

namespace nfs::race {

void NFS_THISCALL Advance_5e1970(void* cursor);

namespace {

struct ActivityCursor {
    GameplayObject* node;
    unsigned mask;
};
static_assert(offsetof(ActivityCursor, node) == 0);
static_assert(offsetof(ActivityCursor, mask) == 4);
static_assert(sizeof(ActivityCursor) == 8);


unsigned short FilterMask(const GameplayObject& object) {
    // The cursor consumes both bytes at +18, including the unknown high byte.
    using MaskWord = unsigned short __attribute__((may_alias));
    return *reinterpret_cast<const volatile MaskWord*>(&object.flags);
}

GameplayObject* NextActivity(GameplayObject& object) {
    return static_cast<volatile GameplayObject&>(object).next;
}

}  // namespace

void GameplayActivity::FlushMarkedActivities() {
    GameplayObject* end = GameplayObjectRegistry::ActivityHead();
    ActivityCursor cursor{end, 0xffffffffu};
    if (cursor.node == nullptr) {
        return;
    }
    if (FilterMask(*cursor.node) == 0) {
        Advance_5e1970(&cursor);
    }
    GameplayObject* node = cursor.node;
    const unsigned mask = cursor.mask;
    if (node == nullptr) {
        return;
    }

    for (;;) {
        auto& activity = *reinterpret_cast<GameplayActivity*>(node);
        if (static_cast<volatile GameplayActivity&>(activity).running != 0) {
            // Suspend clears the mark, propagates stream use, flushes handlers,
            // and resets the owned tree with fresh head reads between stores.
            activity.Suspend();
            end = GameplayObjectRegistry::ActivityHead();
        }
        node = NextActivity(*node);
        for (;;) {
            if (node == end) {
                return;
            }
            if ((mask & FilterMask(*node)) != 0) {
                break;
            }
            node = NextActivity(*node);
        }
    }
}

void RefreshMarked_5f4830() {
    GameplayActivity::FlushMarkedActivities();
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f4830, nfs::race::RefreshMarked_5f4830);
NFS_DIAGNOSTIC_CODE(0x005f4830, nfs::race::RefreshMarked_5f4830);
