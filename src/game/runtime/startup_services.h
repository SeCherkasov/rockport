#pragma once

namespace nfs::game {

// Process services started before resource and game-subsystem initialization.
class StartupServices final {
public:
    static unsigned Initialize(int argc, char** argv);
};

}  // namespace nfs::game
