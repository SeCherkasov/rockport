#pragma once

#include "game/frontend/legacy/rideinfo.h"

namespace nfs::frontend {

// Two complete 0x310-byte copies are observed by Capture and Commit.
// State ends at +0x62d; this is a 0x630-byte view, not an allocation claim.
struct __attribute__((may_alias)) GarageCarPreviewSession {
    RideInfo pendingRide;
    RideInfo displayedRide;
    unsigned char pendingPresent;
    unsigned char displayedPresent;
    unsigned char unk_622[2];
    unsigned pendingHandle;
    unsigned displayedHandle;
    unsigned char selectionChanged;
    unsigned char firstCompositeSlot;
    unsigned char unk_62e[2];

    static GarageCarPreviewSession& Global();
    static GarageCarPreviewSession& Storage();
    GarageCarPreviewSession* Initialize();
    void ClearHandles();
    void UnloadCars();
    void UnloadPending();
    void Capture(const volatile unsigned* sourceArgument);
    RideInfo* PendingRide();
    RideInfo* DisplayedRide();
    void AcknowledgeSelection();
    void CommitIfReady();

private:
    struct GlobalInitialization;
    static void InitializeGlobal(void*);
    static void ReleaseFailedGlobal(void*);
};
static_assert(sizeof(RideInfo) == 0x310);
static_assert(sizeof(GarageCarPreviewSession) == 0x630);
static_assert(offsetof(GarageCarPreviewSession, displayedRide) == 0x310);
static_assert(offsetof(GarageCarPreviewSession, pendingPresent) == 0x620);
static_assert(offsetof(GarageCarPreviewSession, displayedPresent) == 0x621);
static_assert(offsetof(GarageCarPreviewSession, pendingHandle) == 0x624);
static_assert(offsetof(GarageCarPreviewSession, displayedHandle) == 0x628);
static_assert(offsetof(GarageCarPreviewSession, selectionChanged) == 0x62c);
static_assert(offsetof(GarageCarPreviewSession, firstCompositeSlot) == 0x62d);

} // namespace nfs::frontend
