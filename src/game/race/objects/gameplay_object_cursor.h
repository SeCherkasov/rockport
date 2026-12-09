#pragma once

#include <cstddef>

namespace nfs::race {

struct GameplayObject;
struct GameplayHandler;

// The native cursor is also used in caller-owned two-word storage.
struct __attribute__((may_alias)) GameplayObjectCursor {
    GameplayObject* volatile current;
    volatile unsigned mask;

    void BeginActivities(unsigned filter);
    void BeginHandlers(unsigned filter);
    unsigned NextActivity();
    void NextHandler();

    GameplayObject* CurrentActivity() const { return current; }
    GameplayHandler* CurrentHandler() const {
        return reinterpret_cast<GameplayHandler*>(current);
    }
};
static_assert(offsetof(GameplayObjectCursor, current) == 0);
static_assert(offsetof(GameplayObjectCursor, mask) == 4);
static_assert(sizeof(GameplayObjectCursor) == 8);

}  // namespace nfs::race
