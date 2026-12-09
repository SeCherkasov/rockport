#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

struct MarkerSourceFrame;

// The role follows PickMarker and the marker events in native Update; the
// original class name is unknown. Module8 allocates exactly 0x20 bytes.
struct __attribute__((may_alias)) MarkerSoundStateManager {
    unsigned vtable;
    float elapsed;
    unsigned stepWord;
    unsigned managerKind;
    void* firstState;
    unsigned stateCount;
    unsigned char enteredWorld;
    unsigned char unk_19[3];
    unsigned countdown;

    MarkerSoundStateManager* Construct();
    void Destroy();
    MarkerSoundStateManager* Delete(const volatile unsigned& flags);
    void EnterWorld();
    void* PickMarker(const volatile unsigned& queryWord);
    void Update(const volatile unsigned& step);
    static void ScanNearbySmackables();

private:
    bool HasConflictingMarker(void* head, void* query);
    void* SelectAvailableMarker(void* head, void* query);
    void ProcessSource(MarkerSourceFrame& frame, unsigned index,
                       unsigned& heldOffset);
    void EmitMarkers(MarkerSourceFrame& frame, void** entries, unsigned index);
};
static_assert(offsetof(MarkerSoundStateManager, firstState) == 0x10);
static_assert(offsetof(MarkerSoundStateManager, enteredWorld) == 0x18);
static_assert(offsetof(MarkerSoundStateManager, countdown) == 0x1c);
static_assert(sizeof(MarkerSoundStateManager) == 0x20);

void* NFS_THISCALL ConstructMarkerStateManager_4d9c10(void*);

}  // namespace nfs::audio
