#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include <cstddef>

namespace nfs::frontend {
struct UITrackMapStreamer;

// Complete allocation: shared screen prefix, held activity and owned track map.
struct __attribute__((may_alias)) EngageEventDialog {
    static void* __attribute__((naked, noipa)) Create(void* setup);
    static void* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static EngageEventDialog* NFS_THISCALL __attribute__((naked, noipa))
        Construct(EngageEventDialog* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Destroy(EngageEventDialog* self);
    static EngageEventDialog* NFS_THISCALL __attribute__((naked, noipa))
        Delete(EngageEventDialog* self, unsigned flags);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        HandleMessage(EngageEventDialog* self, unsigned message, void* source,
                      unsigned unusedFirst, unsigned unusedSecond);

    BaseScreen base;
    void* activity;
    UITrackMapStreamer* trackMap;
    void* mapWidget;

private:
    struct Construction;
    struct Destruction;
    static EngageEventDialog* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(EngageEventDialog* self, const volatile unsigned char& flags);
    static EngageEventDialog* __attribute__((noipa, force_align_arg_pointer))
        ConstructFromCell(EngageEventDialog* self, volatile unsigned& setup);
    void* Package() const;
    void PublishTrackImage(void* race);
    void PublishRaceLabels(void* race);
    void PublishRaceLength(void* race, volatile unsigned& scratch);
    void PublishCops(void* race);
    void* PublishRecord(void* race, volatile unsigned& scratch);
    void PublishRecordSpeeds(void* score, volatile unsigned& scratch);
    void PublishPrize(void* race);
    void LocateMapWidget();
};
static_assert(offsetof(EngageEventDialog, base) == 0);
static_assert(offsetof(EngageEventDialog, activity) == 0x2c);
static_assert(offsetof(EngageEventDialog, trackMap) == 0x30);
static_assert(offsetof(EngageEventDialog, mapWidget) == 0x34);
static_assert(sizeof(EngageEventDialog) == 0x38);
}  // namespace nfs::frontend
