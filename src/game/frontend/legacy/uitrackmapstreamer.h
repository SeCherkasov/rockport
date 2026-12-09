#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

// UITrackMapStreamer, as its methods read it. Offsets are from the bodies at
// 0x00510D30, 0x00510DA0, 0x0051DBC0, 0x00546400, 0x0055A280; the size is not
// known (no allocation site read).
struct UITrackMapStreamer {
    void* field_0;
    unsigned char field_4;
    unsigned char field_5;
    unsigned char field_6;
    unsigned char field_7;
    unsigned char pad_8[0xc];
    unsigned field_14;
    unsigned char pad_18[0x4];
    unsigned char field_1c;
    unsigned char pad_1d[0x57];
    unsigned char field_74;
    unsigned char pad_75[0x57];
    unsigned char field_cc;

    // Raw fronts retain the original incoming words; callback scratch aliases them.
    static UITrackMapStreamer* NFS_THISCALL Construct(UITrackMapStreamer* self);
    static void NFS_THISCALL Attach(UITrackMapStreamer* self, void* record,
                                    void* subtree, void* reserved, void* tag);
    // Compatibility result is opaque native EAX, not a success code.
    static unsigned NFS_THISCALL SetMapLoaded(UITrackMapStreamer* self, unsigned current);

    // Transform raw replies retain native bits; only ReciprocalScale is numeric.
    static unsigned NFS_THISCALL UpdateMap(UITrackMapStreamer* self);
    static void NFS_THISCALL CalculateBounds(UITrackMapStreamer* self, float* low, float* high);
    static unsigned NFS_THISCALL InitializeParts(UITrackMapStreamer* self);
    static long double NFS_THISCALL ReciprocalScale(UITrackMapStreamer* self);
    static void* NFS_THISCALL ReadPan(UITrackMapStreamer* self, float* pair);
    static unsigned NFS_THISCALL ZoomToTrack(UITrackMapStreamer* self);
    static unsigned NFS_THISCALL PanToTrack(UITrackMapStreamer* self);
    static unsigned NFS_THISCALL CommitScale(UITrackMapStreamer* self, const float* pair);
    static unsigned NFS_THISCALL CommitPan(UITrackMapStreamer* self, const float* pair);
    static unsigned NFS_THISCALL ResetScale(UITrackMapStreamer* self, unsigned char keep);
    static unsigned NFS_THISCALL ResetPan(UITrackMapStreamer* self, unsigned char keep);

private:
    static unsigned UpdateMapBody(UITrackMapStreamer* self)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned InitializePartsBody(UITrackMapStreamer* self)
        __attribute__((noipa, force_align_arg_pointer));
    static long double ReciprocalScaleBody(UITrackMapStreamer* self)
        __attribute__((noipa, force_align_arg_pointer));
    static void* ReadPanBody(UITrackMapStreamer* self, float* pair)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ZoomToTrackBody(UITrackMapStreamer* self)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned PanToTrackBody(UITrackMapStreamer* self)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CommitScaleBody(UITrackMapStreamer* self, const float* pair)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CommitPanBody(UITrackMapStreamer* self, const float* pair)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ResetScaleBody(UITrackMapStreamer* self, unsigned char keep)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ResetPanBody(UITrackMapStreamer* self, unsigned char keep)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CalculateBoundsFromCells(UITrackMapStreamer* self,
                                              volatile unsigned* incoming,
                                              unsigned reply)
        __attribute__((noipa, force_align_arg_pointer));
    static void CalculateSquare(const float* size, const float* place, float* corners);
    static unsigned Reflow(UITrackMapStreamer* self, bool pan);
    static unsigned FreezePart(unsigned char* part, bool reset, bool keep);
    static unsigned ResetPart(UITrackMapStreamer* self, unsigned char keep, bool pan);
    static UITrackMapStreamer* ConstructBody(UITrackMapStreamer* self)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned AttachFromCells(UITrackMapStreamer* self,
                                     volatile unsigned* incoming)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned SetMapFromCell(UITrackMapStreamer* self,
                                    volatile unsigned& current)
        __attribute__((noipa, force_align_arg_pointer));
    static void InitializeTransforms(UITrackMapStreamer* self);
    static void StartPackageReservation(UITrackMapStreamer* self);
    static unsigned SelectMapKey(UITrackMapStreamer* self);
    static unsigned ReplaceMap(UITrackMapStreamer* self,
                                volatile unsigned& current, unsigned heldCurrent,
                                unsigned wanted);
    static unsigned RefreshMap(UITrackMapStreamer* self, unsigned heldCurrent);
};

static_assert(offsetof(UITrackMapStreamer, field_0) == 0x0);
static_assert(offsetof(UITrackMapStreamer, field_4) == 0x4);
static_assert(offsetof(UITrackMapStreamer, field_5) == 0x5);
static_assert(offsetof(UITrackMapStreamer, field_6) == 0x6);
static_assert(offsetof(UITrackMapStreamer, field_7) == 0x7);
static_assert(offsetof(UITrackMapStreamer, field_14) == 0x14);
static_assert(offsetof(UITrackMapStreamer, field_1c) == 0x1c);
static_assert(offsetof(UITrackMapStreamer, field_74) == 0x74);
static_assert(offsetof(UITrackMapStreamer, field_cc) == 0xcc);

}  // namespace nfs::frontend
