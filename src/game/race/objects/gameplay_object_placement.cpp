#include "game/race/objects/gameplay_object.h"
#include "game/race/placements/gameplay_marker.h"
#include "game/race/placements/gameplay_trigger.h"

#include "core/original.h"

namespace nfs::race {
GameplayObjectKind GameplayObject::Kind() {
    using Query = GameplayObjectKind NFS_THISCALL(GameplayObject*);
    auto* const method = reinterpret_cast<Query*>(reinterpret_cast<void**>(vtable)[1]);
    return method(this);
}

namespace {
template<class Words> void CopyVector(void* output, const volatile Words& source) {
    typedef unsigned RawWord __attribute__((may_alias));
    auto* const target = static_cast<volatile RawWord*>(output);
    // Raw, sequential copies retain NaN payloads and partially overlapping
    // outputs, as the MOV pairs in 5e2970/5dacf0 do.
    target[0] = source.x;
    target[1] = source.y;
    target[2] = source.z;
}
}

bool GameplayObject::ReadPosition(void* output) {
    switch (Kind()) {
    case GameplayObjectKind::Marker:
        CopyVector(output, reinterpret_cast<GameplayMarker*>(this)->position);
        return true;
    case GameplayObjectKind::Trigger:
        CopyVector(output, reinterpret_cast<GameplayTrigger*>(this)->placement.position);
        return true;
    default:
        return false;
    }
}

bool GameplayObject::ReadDirection(void* output) {
    switch (Kind()) {
    case GameplayObjectKind::Marker:
        CopyVector(output, reinterpret_cast<GameplayMarker*>(this)->direction);
        return true;
    case GameplayObjectKind::Trigger:
        CopyVector(output, reinterpret_cast<GameplayTrigger*>(this)->placement.direction);
        return true;
    default:
        return false;
    }
}

}  // namespace nfs::race
