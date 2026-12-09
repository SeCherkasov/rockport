#pragma once

#include <memory>
#include <cstdint>

namespace nfs::platform::render { struct SharedMaterialParameters; }
namespace nfs::render::xbox360 {

struct RainVertex { float x, y, z; std::uint32_t colour; float u, v; };
struct RainDrawRecord {
    RainVertex quad[4];
    float localCenter[4];
    float baseAlphaRef[4];
};
static_assert(sizeof(RainVertex)==24);
static_assert(sizeof(RainDrawRecord)==128);
struct RainRecordInput {
    float x, y, remaining, lifetime, size;
    int atlas;
    int viewWidth, viewHeight;
    unsigned renderHeight;
};
// Exact scalar binary32 boundaries from ASI0x1003e960..0x1003eb85.
bool BuildRainDrawRecord(RainDrawRecord&, const RainRecordInput&);

// Source onscreen rain has its own material and transient 128-byte draw records.
// The seeded simulation list remains owned by Rain and is never modified here.
class RainOwner {
public:
    explicit RainOwner(void* device);
    ~RainOwner();
    bool Prepare(platform::render::SharedMaterialParameters* shared);
    bool PrepareTextures();
    bool Ready() const;
    bool Draw(void* background, unsigned renderWidth, unsigned renderHeight);
private:
    struct State;
    std::unique_ptr<State> state_;
};

// Borrowed from the existing HDR device lifecycle owner; no second reset hook.
RainOwner* GetRainOwner(void* device);
} // namespace nfs::render::xbox360
