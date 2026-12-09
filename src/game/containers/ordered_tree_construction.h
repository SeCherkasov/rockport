#pragma once

#include "game/containers/ordered_tree.h"
#include "game/containers/ordered_tree_sentinels.h"

namespace nfs::containers {
using OrderedTreeHeadFactory = void*();

// Existing allocation factories own extent, color and initial payload policy.
// Construction owns the end marker and the three self-link publications.
struct OrderedTreeConstructionPolicy {
    OrderedTreeHeadFactory* allocateHead;
    unsigned endMarkerOffset;
};
}  // namespace nfs::containers
