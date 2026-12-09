#pragma once

namespace nfs::net {
// Returns the session group, or -1 for an unsupported channel/kind pair.
int ClassifySessionChannel(int channel, int kind);
}  // namespace nfs::net
