#pragma once
#if defined(__x86_64__)
#include "game/audio/controllers/position_sound_native.h"
#else
#include "core/original.h"
#include "game/audio/controllers/sound_controller.h"
#include <cstddef>
namespace nfs::audio {
// Native table8970F8. Factory4C6140 allocates5C; construction deliberately
// leaves the four signed length cells at4C..58 untouched.
struct __attribute__((may_alias)) ObjectPositionSoundController {
    SoundController base;
    unsigned unk_20, unk_24;
    const float* position;
    const void* unk_2c;
    const float* referencePosition;
    float firstDistance, previousFirstDistance;
    float secondDistance, previousSecondDistance;
    unsigned segment;
    unsigned char unk_48, unk_49, unk_4a, unk_4b;
    float firstLength, previousFirstLength;
    float secondLength, previousSecondLength;

    ObjectPositionSoundController* Construct();
    void Destroy();
    ObjectPositionSoundController* Delete(const volatile unsigned& flags);
    static const void* NFS_THISCALL FactoryTag(const ObjectPositionSoundController*);
    static const char* NFS_THISCALL FactoryClassName(const ObjectPositionSoundController*);
    template <class Pointer, std::size_t FieldOffset>
    static Pointer NFS_THISCALL StoreSourcePointer(ObjectPositionSoundController*, Pointer);
    unsigned ClearSources();
    void SelectNearer(volatile unsigned& tagWord);
    void Update(const volatile unsigned& elapsedWord);
    void UpdateDoppler();
    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL UpdateDistances(ObjectPositionSoundController*);
};
void* NFS_THISCALL ConstructObjectPosition_4bf270(void* self);
void NFS_THISCALL DestroyObjectPositionController(void* self);
static_assert(sizeof(ObjectPositionSoundController) == 0x5c);
static_assert(offsetof(ObjectPositionSoundController, position) == 0x28);
static_assert(offsetof(ObjectPositionSoundController, referencePosition) == 0x30);
static_assert(offsetof(ObjectPositionSoundController, segment) == 0x44);
static_assert(offsetof(ObjectPositionSoundController, firstLength) == 0x4c);
}  // namespace nfs::audio

#endif
