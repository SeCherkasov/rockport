#pragma once

#include <cstddef>

namespace nfs::world {

// World_OneShotEffect message payload. Collection pointers remain raw words
// until the corresponding attribute handle is built.
struct __attribute__((may_alias)) OneShotEffectRequest {
    unsigned unknown00;
    unsigned volatile position[3];
    unsigned volatile worldId;
    unsigned volatile heading[3];
    void* volatile effectsCollection;
    void* volatile firstCollection;
    void* volatile secondCollection;
    unsigned volatile soundKey;
};
static_assert(offsetof(OneShotEffectRequest, worldId) == 0x10);
static_assert(offsetof(OneShotEffectRequest, effectsCollection) == 0x20);
static_assert(offsetof(OneShotEffectRequest, soundKey) == 0x2c);
static_assert(sizeof(OneShotEffectRequest) == 0x30);

class OneShotWorldEffect {
public:
    static int Dispatch(const OneShotEffectRequest* request);

private:
    friend struct OneShotEffectEntries;
    struct DispatchFrame;
    static int DispatchIncoming(const OneShotEffectRequest* const volatile& request);
    static void Run(void* payload);
    static void ReleaseOne(void* payload);
    static void ReleaseRemaining(void* payload);
    static void Classify(DispatchFrame& frame);
    static bool PrepareCurves(DispatchFrame& frame);
    static void AcquireWorldMotion(DispatchFrame& frame);
    static void EmitVisual(DispatchFrame& frame);
    static void EmitSound(DispatchFrame& frame);
};

int DispatchOneShotWorldEffect(void* request);

}  // namespace nfs::world
