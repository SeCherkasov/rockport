#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// CareerSettings, as its methods read it. Offsets are from the bodies at
// 0x0057F530, 0x0057F570, 0x005A3950; the size is not known (no constructor
// read). A field is declared only where every body reads it as one type; the
// rest stay At<>.
struct CareerSettings {
    void* NFS_THISCALL SaveProfile(void* cursor, void* end);
    unsigned char* NFS_THISCALL LoadProfile(unsigned char* cursor, unsigned char* end);

    // 5A3950: thiscall, one byte-valued stack word, RET4, no formal reply.
    // Static function address is an ordinary callable address, not a member pointer.
    static void __attribute__((naked, noipa)) NFS_THISCALL
    StartCareer(CareerSettings* settings, char proceed);

    // Initialize the existing career message availability records.
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ResetMessages(CareerSettings* settings);

    static void NFS_THISCALL MarkVersionClaimed(CareerSettings*);

    // 57F570: choose the existing career continuation and publish its transition.
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ResumeCareer(CareerSettings* settings);

    // Whole57F770 formats and uppercases the existing case-file name.
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        GenerateCaseFileName(CareerSettings* settings);

    // Whole57F530 reserves the demo marker once, then publishes flag17.
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        EnsureDemoMarker(CareerSettings* settings);

    unsigned SelectedCarKey() const volatile { return field_0; }

    unsigned field_0;
    unsigned field_4;
    unsigned char field_8;

private:
    static bool IsVersionClaimed(const char* version);
    static void SelectCareerRace(const char* name);
    static void PublishCareerStartCar();
    static void FinishCareerSelection();
    static void MarkCareerTransition();
    struct __attribute__((may_alias)) MessageSlot {
        unsigned char messageIndex;
        unsigned char status;
        unsigned char unknown_02[2];
        void ResetAvailability(unsigned index) volatile;
    };
    static_assert(sizeof(MessageSlot) == 4);
    volatile MessageSlot& MessageSlotAt(unsigned index);
    void ClearMessageProgress();
    static void PrepareCareer(CareerSettings* settings);
    static void ClaimSpecialStartRows(CareerSettings* settings);
    static void ContinueCareer(CareerSettings* settings);
    static void BeginFirstRace();
    static void ClearPendingTransition();
    static void __attribute__((noipa, force_align_arg_pointer))
    StartCareerArguments(CareerSettings* settings, const volatile char* proceed);
};
static_assert(offsetof(CareerSettings, field_0) == 0x0);
static_assert(offsetof(CareerSettings, field_4) == 0x4);
static_assert(offsetof(CareerSettings, field_8) == 0x8);

}  // namespace nfs::frontend
