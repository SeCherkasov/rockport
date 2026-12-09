#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/uiwidgetmenu.h"

namespace nfs::frontend {

// A saved pursuit occupies 38 bytes. Only the fields consumed by this screen
// are described; the player profile and its other records remain borrowed.
struct __attribute__((may_alias)) PursuitHistoryRecord {
    unsigned char unk_00[0x0c];
    unsigned carKey;
    unsigned bounty;
    int elapsedTime;
    unsigned char unk_18[0x20];
};
static_assert(sizeof(PursuitHistoryRecord) == 0x38);
static_assert(offsetof(PursuitHistoryRecord, elapsedTime) == 0x14);

// Factory 5711A0 allocates 130 bytes; the inherited menu is exactly 124.
struct __attribute__((may_alias)) RapSheetPursuitRecordsScreen {
    UIWidgetMenu menu;
    unsigned actionKey;
    unsigned focusedKey;
    unsigned recordCount;

    RapSheetPursuitRecordsScreen* Initialize(void* setup);
    void Destroy();
    RapSheetPursuitRecordsScreen* Delete(const volatile unsigned& flags);
    static RapSheetPursuitRecordsScreen* Create(void* const& setup);
    void Populate();
    void HandleMessage(unsigned message, const volatile unsigned& payloadCell);

private:
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void PublishSummary(void* profile);
    void PublishRecord(PursuitHistoryRecord* record, unsigned row, int elapsed);
    void PublishEmptyRecord(unsigned row);
    void DisableEmptyButton(const char* package, unsigned key);
    void HideEmptyGroup(unsigned key);
    void RestoreLastSelection();
    void OpenSelectedRecord();
};
static_assert(sizeof(RapSheetPursuitRecordsScreen) == 0x130);
static_assert(offsetof(RapSheetPursuitRecordsScreen, actionKey) == 0x124);
static_assert(offsetof(RapSheetPursuitRecordsScreen, focusedKey) == 0x128);
static_assert(offsetof(RapSheetPursuitRecordsScreen, recordCount) == 0x12c);

}  // namespace nfs::frontend
