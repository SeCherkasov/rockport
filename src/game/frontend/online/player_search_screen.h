#pragma once

#include <cstddef>
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// Native table 89b320; factory 557750 allocates exactly 0x38 bytes.
struct __attribute__((may_alias)) OnlinePlayerSearchScreen {
    BaseScreen base;
    unsigned char unk_2c[4];
    unsigned unk_30;
    unsigned char edited;
    unsigned char unk_35[3];

    // The entry uses this private result to tail-forward the original packet.
    struct ForwardedMessage {
        void* engine;
        unsigned active;
    };
    OnlinePlayerSearchScreen* Initialize(void* setup);
    void Destroy();
    OnlinePlayerSearchScreen* Delete(const volatile unsigned char* flags);
    static OnlinePlayerSearchScreen* Create(const volatile unsigned& setup);
    void ResetInput();
    ForwardedMessage HandleMessage(volatile unsigned* arguments);

private:
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void DestroyBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void StopCaretScript();
    void ClearSearchLabel();
    void BeginEditing();
    void StoreEditedName();
    static void RewriteMessage(volatile unsigned* arguments, unsigned message);
};
static_assert(sizeof(OnlinePlayerSearchScreen) == 0x38);
static_assert(offsetof(OnlinePlayerSearchScreen, unk_30) == 0x30);
static_assert(offsetof(OnlinePlayerSearchScreen, edited) == 0x34);
static_assert(sizeof(OnlinePlayerSearchScreen::ForwardedMessage) == 8);
static_assert(offsetof(OnlinePlayerSearchScreen::ForwardedMessage, active) == 4);

}  // namespace nfs::frontend
