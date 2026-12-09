#pragma once

#include <span>

namespace nfs::platform::resolutions {
struct Mode { unsigned width, height, refresh; };
void Initialize(void* api, unsigned adapter);
std::span<const Mode> List();
unsigned DefaultIndex();
unsigned Normalize(unsigned index);
Mode Get(unsigned index);
unsigned DecodeStored(unsigned packed);
unsigned EncodeStored(unsigned index);
unsigned CurrentRefresh();
// Refresh of the monitor hosting the game, with a 60 Hz fallback.
unsigned MonitorRefresh();
}
