#pragma once

namespace nfs::sim {
struct WorldStreamingServices {
    void* context;
    bool (*hasSystem)(void*);
    void* (*streamer)(void*);
    void (*clear)(void* streamer);
    void (*setPosition)(void* streamer, const unsigned* point);
    void (*pause)(void* context);
    void (*advance)(void* streamer);
    void (*blockUntilLoaded)(void* streamer);
    void (*service)(void* streamer);
};

void StreamWorldPosition(const float* const volatile& position, const volatile unsigned& block,
                         const WorldStreamingServices& services);
} // namespace nfs::sim
