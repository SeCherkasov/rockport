#pragma once

namespace nfs::sim {

// Shared policy for selecting simulation objects eligible for model removal.
struct ModelRemovalPolicy final {
    static bool CanRemove(void* object);
};

}  // namespace nfs::sim
