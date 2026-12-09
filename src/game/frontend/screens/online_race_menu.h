#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
// These are the caller's four physical stack cells, not a copied message.
struct OnlineRaceMessage {
    unsigned message;
    void* payload;
    unsigned third;
    unsigned fourth;
};
static_assert(sizeof(OnlineRaceMessage) == 0x10);
static_assert(offsetof(OnlineRaceMessage, payload) == 4);
static_assert(offsetof(OnlineRaceMessage, third) == 8);
static_assert(offsetof(OnlineRaceMessage, fourth) == 0xc);

struct __attribute__((may_alias)) OnlineRaceMenu {
    union {
        IconScrollerMenu menu;
        struct {
            unsigned char unk_00[0x57];
            unsigned char field_57;
            unsigned char unk_58[0xb8];
            int field_110;
            unsigned char unk_114[5];
            unsigned char field_119;
            unsigned char field_11a;
            unsigned char unk_11b;
            unsigned char field_11c;
            unsigned char unk_11d[0xc];
            unsigned char field_129;
            unsigned char unk_12a[0x1e];
        };
    };
    unsigned unk_148;

    OnlineRaceMenu* Initialize(void* setup);
    void SetupNotifications();
    // True asks the ABI front to reuse the original cells for a tail transition.
    bool PrepareMessageTransition(volatile OnlineRaceMessage& arguments);

private:
    void AddNotification(unsigned key, unsigned tag, unsigned table, const void* cleanupTag);
    void RestoreNotificationMode();
    void DetachSelectedEntry();
    bool IsOnScreenStack();
};
static_assert(sizeof(OnlineRaceMenu) == 0x14c);
static_assert(offsetof(OnlineRaceMenu, field_57) == 0x57);
static_assert(offsetof(OnlineRaceMenu, field_110) == 0x110);
static_assert(offsetof(OnlineRaceMenu, field_119) == 0x119);
static_assert(offsetof(OnlineRaceMenu, field_11a) == 0x11a);
static_assert(offsetof(OnlineRaceMenu, field_11c) == 0x11c);
static_assert(offsetof(OnlineRaceMenu, field_129) == 0x129);
static_assert(offsetof(OnlineRaceMenu, unk_148) == 0x148);
}  // namespace nfs::frontend
