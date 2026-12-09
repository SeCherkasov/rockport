#pragma once
namespace nfs::audio {
class WorldStreamingState final {
public:
    // The native entry promises AL only. Null skips the strict interior test.
    static unsigned char IsActiveFor(const void* pointer);
};
}
