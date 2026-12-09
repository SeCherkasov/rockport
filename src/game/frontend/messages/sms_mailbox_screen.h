#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/messages/sms_inbox.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) SmsMailboxRow {
    unsigned table;
    unsigned char unk_04[0x10];
    void* unreadIcon;
    void* textOrRecord;
};
static_assert(sizeof(SmsMailboxRow) == 0x1c);
static_assert(offsetof(SmsMailboxRow, textOrRecord) == 0x18);

// Factory 570DE0 allocates EC bytes. The embedded scroller keeps its own
// row/data cleanup policies; its selected datum names the current SMS record.
struct __attribute__((may_alias)) SmsMailboxScreen {
    BaseScreen base;
    ArrayScroller messages;
    union {
        unsigned short selectedIds;
        struct { unsigned char selectedCareer; unsigned char selectedOther; };
    };
    unsigned char unk_e2[2];
    unsigned pendingAction;
    unsigned char careerCategory;
    unsigned char openRequestedRecord;
    unsigned char readerVisible;
    unsigned char refreshPending;

    SmsMailboxScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    void RefreshHelp();
    SmsMailboxScreen* Delete(const volatile unsigned& flags);
    static SmsMailboxScreen* Create(void* const& setup);
    void AddRow(volatile unsigned& numberCell);
    void AppendRecord(SmsRecord* volatile& recordCell);
    void Rebuild();
    void ToggleCategory();
    bool HandleMessage(unsigned message, unsigned second, unsigned third,
                       unsigned fourth, volatile unsigned* originalPacket);

private:
    struct Lifetime;
    struct Allocation;
    struct RowConstruction;
    struct RecordRing;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructRow(void* payload);
    static void ReleaseRow(void* payload);
    static void RebuildBody(void* payload);
    static void ReleaseRing(void* payload);
    void InitializeSelection(void* setup, volatile unsigned& scratch);
    void AnnounceMailbox();
    void UpdateCategoryHelp(bool careerUnread, bool otherUnread);
    void RestoreSelection();
    void SelectReadAction();
    void PostReadAction();
    void ShowSelectedMessage();
    void RefreshReaderState();
    void RememberSelection();
};

static_assert(sizeof(SmsMailboxScreen) == 0xec);
static_assert(offsetof(SmsMailboxScreen, messages) == 0x2c);
static_assert(offsetof(SmsMailboxScreen, selectedIds) == 0xe0);
static_assert(offsetof(SmsMailboxScreen, pendingAction) == 0xe4);
static_assert(offsetof(SmsMailboxScreen, careerCategory) == 0xe8);
static_assert(offsetof(SmsMailboxScreen, refreshPending) == 0xeb);

}  // namespace nfs::frontend
