#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {
using DrawEffectWord = unsigned __attribute__((may_alias));
struct DrawVehicleResources;
struct DrawVehicleEffectPlaybackState;
struct KeyedDrawVehicleEffect;

// Native S+4 becomes the allocation/value slot; the remaining words stay live
// until Set, after the allocation, construction and list callbacks.
struct __attribute__((may_alias)) DrawVehicleEffectArguments {
    volatile DrawEffectWord keyOrEffect;
    volatile DrawEffectWord subject;
    volatile DrawEffectWord origin;
    volatile DrawEffectWord heading;
    volatile DrawEffectWord flag;
};
static_assert(sizeof(DrawVehicleEffectArguments) == 20);
static_assert(offsetof(DrawVehicleEffectArguments, flag) == 16);

class DrawVehicleEffectPlayback {
public:
    static void NFS_THISCALL Play(void* owner, unsigned key, unsigned subject,
                                  unsigned origin, unsigned heading, unsigned flag);
    static void PlayIncoming(DrawVehicleResources& owner,
                             volatile DrawVehicleEffectArguments& incoming);
private:
    static KeyedDrawVehicleEffect* FindEffect(DrawVehicleResources& owner, unsigned key);
    static KeyedDrawVehicleEffect* CreateEffect(DrawVehicleEffectPlaybackState& state);
    static void AppendEffect(DrawVehicleEffectPlaybackState& state,
                             KeyedDrawVehicleEffect* effect);
    static void Run(void* payload);
    static void ReleaseAllocation(void* payload);
};
}  // namespace nfs::car
