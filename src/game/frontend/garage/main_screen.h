#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::message { struct ActionQueue; }

namespace nfs::frontend {

struct FrontEndRenderingCar;

// Known prefix of GarageMainScreen (constructor 0x007BEED0). These methods
// do not establish the complete screen allocation size.
struct GarageMainScreen {
    // Queue the native garage return event on the current front-end manager.
    static void* QueueReturnEvent();
    static void NFS_THISCALL UpdateCarDisplayPose(
        GarageMainScreen* self, FrontEndRenderingCar* rig);
    static void NFS_THISCALL SetRideInfo(
        GarageMainScreen* self, unsigned* car, int unused);
    // The resource group owns one base-screen cleanup credit during teardown.
    unsigned Destroy();
    GarageMainScreen* Delete(volatile unsigned char& flags);
    void DrainInputAxes();
    void SeedInputAxes();
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Update(GarageMainScreen* screen, unsigned unused);
    // The original indexes words starting at +0x60, including adjacent UI
    // pointers for nonzero slots. This is a borrowed raw lookup, not an array.
    message::ActionQueue* InputQueueAt(int slot) const;

    unsigned vtable;
    unsigned char unk_04[0xc];
    const char* packageName;
    unsigned char unk_14[0x18];
    void* previewCar;
    unsigned unk_30;
    union { void* unk_34; void* ownedChain; };
    struct PassRecords {
        unsigned unk_00;
        unsigned unk_04;
        unsigned unk_08;
        unsigned unk_0c;
        unsigned char* elements;
    };
    union { unsigned char unk_38[0x14]; PassRecords passRecords; };
    void* poseController;
    int mode;
    unsigned unk_54;
    unsigned char posesPending;
    unsigned char unk_59[0x7];
    message::ActionQueue* inputQueue;
    void* unk_64;
    void* unk_68;
    unsigned unk_6c;
    void* host;
    unsigned unk_74;
    unsigned char inputAxesEnabled;
    unsigned char unk_79[3];
    unsigned firstAxisBits;
    unsigned secondAxisBits;
    unsigned pairedAxisBits;
    int unk_88;
private:
    void CaptureAndInvalidateRide(unsigned* car, const volatile unsigned* source);
    void PublishRideTitle(unsigned* car, char* text);
    struct Destruction;
    struct CameraCollectionUpdate;
    void RefreshPendingCar();
    bool UpdateIdleCountdown();
    void RefreshCameraCollection(bool fresh);
    void SeedCameraCollection(const unsigned char* data);
    void FinishPreviewFrame();
    static void ApplyCameraCollection(void*);
    static void ReleaseCameraCollections(void*);
    static void ReleaseBaseAttributes(void*);
    static void ReleaseOwned(void*);
    static void ReleaseBase(void*);
};

// Size of the known prefix, not the allocation size of the complete screen.
static_assert(sizeof(GarageMainScreen) == 0x8c);
static_assert(sizeof(GarageMainScreen::PassRecords) == 0x14);
static_assert(offsetof(GarageMainScreen, passRecords.elements) == 0x48);
static_assert(offsetof(GarageMainScreen, vtable) == 0x0);
static_assert(offsetof(GarageMainScreen, packageName) == 0x10);
static_assert(offsetof(GarageMainScreen, previewCar) == 0x2c);
static_assert(offsetof(GarageMainScreen, unk_30) == 0x30);
static_assert(offsetof(GarageMainScreen, unk_34) == 0x34);
static_assert(offsetof(GarageMainScreen, mode) == 0x50);
static_assert(offsetof(GarageMainScreen, unk_54) == 0x54);
static_assert(offsetof(GarageMainScreen, posesPending) == 0x58);
static_assert(offsetof(GarageMainScreen, inputQueue) == 0x60);
static_assert(offsetof(GarageMainScreen, unk_64) == 0x64);
static_assert(offsetof(GarageMainScreen, unk_68) == 0x68);
static_assert(offsetof(GarageMainScreen, host) == 0x70);
static_assert(offsetof(GarageMainScreen, unk_74) == 0x74);
static_assert(offsetof(GarageMainScreen, inputAxesEnabled) == 0x78);
static_assert(offsetof(GarageMainScreen, secondAxisBits) == 0x80);
static_assert(offsetof(GarageMainScreen, pairedAxisBits) == 0x84);
static_assert(offsetof(GarageMainScreen, unk_88) == 0x88);
static_assert(offsetof(GarageMainScreen, poseController) == 0x4c);
static_assert(offsetof(GarageMainScreen, unk_6c) == 0x6c);
static_assert(offsetof(GarageMainScreen, firstAxisBits) == 0x7c);

}  // namespace nfs::frontend
