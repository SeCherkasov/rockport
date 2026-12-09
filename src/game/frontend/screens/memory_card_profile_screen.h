#pragma once

#include <cstddef>
#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {

// Native table 0x89ed8c; factory 0x5608e0 proves the full 0x148-byte owner.
struct __attribute__((may_alias)) MemoryCardProfileScreen {
    IconScrollerMenu base;

    MemoryCardProfileScreen* Initialize(void* setup);
    void Destroy();
    MemoryCardProfileScreen* Delete(const volatile unsigned char* flags);
    static MemoryCardProfileScreen* Create(const volatile unsigned& setup);
    void BuildOptions();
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
    void PublishProfileName();
    void RefreshThroughTable();
};
static_assert(sizeof(MemoryCardProfileScreen) == 0x148);
static_assert(offsetof(MemoryCardProfileScreen, base) == 0);

}  // namespace nfs::frontend
