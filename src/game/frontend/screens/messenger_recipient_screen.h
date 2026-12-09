#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "game/frontend/widgets/slider_row_list.h"

namespace nfs::frontend {

// The list owns this datum; the messenger borrows its name after selection.
struct __attribute__((may_alias)) MessengerRecipientDatum {
    OptionTextDatum text;
    char name[0x20];
    unsigned ordinal;
    static MessengerRecipientDatum* Allocate();
};

// Observed prefix only. No screen allocation size is inferred from its extent.
struct __attribute__((may_alias)) MessengerRecipientScreen {
    union {
        BaseScreen base;
        struct { unsigned char unk_00[0x10]; void* field_10; unsigned char unk_14[0x18]; };
    };
    union { unsigned char waiting; unsigned char field_2c; };
    unsigned char unk_2d[3];
    union {
        SliderRowList recipients;
        struct {
            unsigned char unk_30[0x24];
            unsigned field_54;
            unsigned char unk_58[4];
            void* field_5c;
            unsigned char unk_60[0x84];
        };
    };
    union { int firstRecipient; int field_e4; };
    union { int recipientCount; unsigned field_e8; };

    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    MessengerRecipientScreen* Create(void* setup);
    MessengerRecipientScreen* Initialize(void* setup);
    void Destroy();
    void BuildVisibleRows();
    void RebuildRecipients();
    void HandleMessage(unsigned message);

private:
    struct Creation;
    static MessengerRecipientScreen* CreateBorrowed(void* const volatile* originalSetup);

    void AppendRecipient(const char* name);
    void HideUnusedRows();
    void SettleRecipients();
    void LeaveRecipientList();
    void OpenMessenger();
};

static_assert(sizeof(MessengerRecipientDatum) == 0x3c);
static_assert(offsetof(MessengerRecipientDatum, name) == 0x18);
static_assert(offsetof(MessengerRecipientDatum, ordinal) == 0x38);
static_assert(offsetof(MessengerRecipientScreen, base) == 0);
static_assert(offsetof(MessengerRecipientScreen, field_10) == 0x10);
static_assert(offsetof(MessengerRecipientScreen, waiting) == 0x2c);
static_assert(offsetof(MessengerRecipientScreen, recipients) == 0x30);
static_assert(offsetof(MessengerRecipientScreen, field_54) == 0x54);
static_assert(offsetof(MessengerRecipientScreen, field_5c) == 0x5c);
static_assert(offsetof(MessengerRecipientScreen, firstRecipient) == 0xe4);
static_assert(offsetof(MessengerRecipientScreen, recipientCount) == 0xe8);
}  // namespace nfs::frontend
