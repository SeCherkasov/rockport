#pragma once
#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
// Factory 0x554A70 proves the complete 0x14c-byte allocation.
struct __attribute__((may_alias)) OnlineQuickJoinScreen {
    IconScrollerMenu menu;
    unsigned char joinRequested;
    unsigned char unk_149[3];
    OnlineQuickJoinScreen* Initialize(void* setup);
    void Destroy();
    OnlineQuickJoinScreen* Delete(const volatile unsigned& flags);
    static OnlineQuickJoinScreen* Create(void* const volatile& setup);
    void BuildChoices();
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);
private:
    struct Construction;
    struct Allocation;
    struct Choice;
    static void ConstructBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void AppendChoice(const Choice&);
    void RequestJoin();
    void ConfirmJoin();
    void PublishFinished();
    void OpenSelectedScreen(volatile unsigned&, volatile unsigned&,
                            volatile unsigned&, volatile unsigned&);
};
static_assert(sizeof(OnlineQuickJoinScreen) == 0x14c);
static_assert(offsetof(OnlineQuickJoinScreen, joinRequested) == 0x148);
}  // namespace nfs::frontend
