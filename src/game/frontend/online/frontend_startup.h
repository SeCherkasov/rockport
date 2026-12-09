#pragma once

namespace nfs::frontend {
struct RivalCareerFlow;

// Creates the frontend services in their native publication order. Shutdown
// remains with the manager, controller and individual service owners.
class FrontendStartup final {
public:
    static RivalCareerFlow* Initialize();
};
}  // namespace nfs::frontend
