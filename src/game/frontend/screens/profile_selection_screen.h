#pragma once

#include <cstddef>
#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {

// Native table 0x89ea94; allocation 0x5599c0 proves the full 0x14c bytes.
struct __attribute__((may_alias)) ProfileSelectionScreen {
    IconScrollerMenu base;
    IconPanelItem* profileRow;

    ProfileSelectionScreen* Initialize(void* setup);
    void Destroy();
    ProfileSelectionScreen* Delete(const volatile unsigned char* flags);
    static ProfileSelectionScreen* Create(const volatile unsigned& setup);
    void BuildProfileRows();
    void RefreshNameGroup();
    struct ForwardedMessage { void* engine; unsigned active; };
    ForwardedMessage HandleMessage(volatile unsigned* arguments);

private:
    struct Lifetime;
    struct Allocation;
    struct RowConstruction;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructRow(void* payload);
    static void ReleaseRow(void* payload);
    static IconPanelItem* MakeRow(unsigned key, unsigned payload, unsigned table);
    void InitializeRowSelection();
    void UpdateProfileAvailability();
    void PublishProfileName();
    void UpdateProfileColor();
    void RefreshThroughTable();
};
static_assert(sizeof(ProfileSelectionScreen) == 0x14c);
static_assert(offsetof(ProfileSelectionScreen, base) == 0);
static_assert(offsetof(ProfileSelectionScreen, profileRow) == 0x148);

}  // namespace nfs::frontend
