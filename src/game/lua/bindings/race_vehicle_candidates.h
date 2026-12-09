#pragma once

#include "game/containers/linked_list.h"

namespace nfs::lua {
// Select eligible parked-vehicle collections in a query box, randomize their
// order, and append up to the requested number to the race's candidate list.
class RaceVehicleCandidates final {
public:
    static bool Select(containers::NodeList* output, unsigned limit, const unsigned* point);
    static bool SelectIncoming(volatile unsigned* arguments);

private:
    struct Selection;
    static void CollectAndSelect(void* context);
    static void FilterAndSelect(void* context);
    static void FilterOne(void* context);
    static void ReleaseInstance(void* context);
    static void ReleaseKept(void* context);
    static void ReleaseFound(void* context);
    static void Shuffle(Selection& selection);
    static void Append(Selection& selection);
};
} // namespace nfs::lua
