#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {

// Factory 570660 allocates 148h for this table. The menu is a complete,
// compatible prefix; this screen introduces no additional owned storage.
struct __attribute__((may_alias)) TrailersOptionsScreen {
    IconScrollerMenu menu;

    static TrailersOptionsScreen* NFS_THISCALL Initialize(
        TrailersOptionsScreen* screen, void* setup);
    static void __attribute__((naked, noipa)) NFS_THISCALL
    Destroy(TrailersOptionsScreen* screen);
    static TrailersOptionsScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Delete(TrailersOptionsScreen* screen, unsigned flags);
    static void __attribute__((naked, noipa)) NFS_THISCALL
    Notify(TrailersOptionsScreen* screen, unsigned message, unsigned first,
           unsigned second, unsigned third);
    static void NFS_THISCALL Configure(TrailersOptionsScreen* screen);
    static TrailersOptionsScreen* Create(void* const& setup);

private:
    struct Construction;
    struct Allocation;
    struct Tail;
    static void ConstructStorage(void* payload);
    static void ReleaseConstruction(void* payload);
    static void AllocateStorage(void* payload);
    static void ReleaseAllocation(void* payload);
    static TrailersOptionsScreen* DeleteArguments(
        TrailersOptionsScreen* screen, const volatile unsigned char* flags);
    static void Route(TrailersOptionsScreen* screen, volatile unsigned* arguments,
                      Tail* tail);
    void BroadcastPlaybackReset();
    void ForwardPlaybackMessage(unsigned message, const volatile unsigned* first,
                                unsigned second, unsigned third);
    unsigned ReadVisibilityState();
    void ResetGarageCaptionAndRefresh();
};

static_assert(sizeof(TrailersOptionsScreen) == 0x148);
static_assert(offsetof(TrailersOptionsScreen, menu) == 0);

}  // namespace nfs::frontend
