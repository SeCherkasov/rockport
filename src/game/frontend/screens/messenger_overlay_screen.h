#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
void NFS_THISCALL HandleMessengerMessage_53a0f0(void*, unsigned, void*, unsigned, unsigned);
// Borrowed session prefix. Only these independently observed words belong to
// the overlay contract; neither its allocation nor the intervening bytes do.
struct __attribute__((may_alias)) MessengerSessionView {
    unsigned char unk_00[0x12c];
    unsigned flags;
    unsigned char unk_130[0x42];
    unsigned char alternateExitText;
    unsigned char unk_173[0x15];
    int notificationState;
};

// The base owns the scroller and its items; the dialog handle is borrowed.
// 0x150 is an observed prefix, not the allocation size.
struct __attribute__((may_alias)) MessengerOverlayScreen {
    union {
        IconScrollerMenu menu;
        struct {
            unsigned char unk_00[0x38];
            void* field_38;
            unsigned char unk_3c[0x1b];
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
    union { unsigned char refreshRequested; unsigned char field_148; };
    unsigned char unk_149[3];
    union { void* heldDialog; void* field_14c; };

    MessengerOverlayScreen* Initialize(void* setup);
    void SetupNotifications();
    void HandleMessage(unsigned message, void* payload, unsigned third, unsigned fourth);

private:
    void HandleMessageArguments(const unsigned& message, void*& payload,
                                unsigned& third, unsigned& fourth);
    friend void NFS_THISCALL HandleMessengerMessage_53a0f0(
        void*, unsigned, void*, unsigned, unsigned);
    static volatile MessengerSessionView* Session();
    void AddNotification(unsigned key, unsigned tag, unsigned table, const void* cleanupTag);
    void PublishNotificationMode();
    void DetachSelectedEntry();
    bool IsOnScreenStack();
    void QueueDismissal();
    void ShowExitDialog();
    void DismissDialog();
};
static_assert(offsetof(MessengerSessionView, flags) == 0x12c);
static_assert(offsetof(MessengerSessionView, alternateExitText) == 0x172);
static_assert(offsetof(MessengerSessionView, notificationState) == 0x188);
static_assert(offsetof(MessengerOverlayScreen, menu) == 0);
static_assert(offsetof(MessengerOverlayScreen, field_38) == 0x38);
static_assert(offsetof(MessengerOverlayScreen, field_57) == 0x57);
static_assert(offsetof(MessengerOverlayScreen, field_110) == 0x110);
static_assert(offsetof(MessengerOverlayScreen, field_119) == 0x119);
static_assert(offsetof(MessengerOverlayScreen, field_11a) == 0x11a);
static_assert(offsetof(MessengerOverlayScreen, field_11c) == 0x11c);
static_assert(offsetof(MessengerOverlayScreen, field_129) == 0x129);
static_assert(offsetof(MessengerOverlayScreen, refreshRequested) == 0x148);
static_assert(offsetof(MessengerOverlayScreen, heldDialog) == 0x14c);
}  // namespace nfs::frontend
