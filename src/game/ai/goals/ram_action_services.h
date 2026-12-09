#pragma once

namespace nfs::ai {
enum class RamInterface { PullAttributes, SpeedControl, Capsule };
// The native owner supplies the actual registry and attribute services.
// Neither callback has a default implementation.
struct RamActionServices {
    void* context;
    void* (*find)(void*, void* registry, RamInterface);
    const void* (*attributeOrDefault)(void*, void* instance, unsigned key);
};
} // namespace nfs::ai
