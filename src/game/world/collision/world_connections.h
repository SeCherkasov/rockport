#pragma once

namespace nfs::world {

// Fetch bodies before effects, forwarding one captured simulation step word.
struct WorldConnections {
    static void FetchData(unsigned stepBits);
};

}  // namespace nfs::world
