#pragma once
#include "game/anim/channels/door_fade_storage.h"

namespace nfs::anim {
struct NativePoseChannel;
void AdvanceDoorFades(DoorFadeState& state, float* output,
                      const volatile unsigned& step);

// Native owners borrow decoded pointer fields; quantised term/packed blobs
// retain their original byte layout (count, packing, floor/scale/neutral).
struct NativeTrackDefinition {
    const void* volatile quantised;
    const unsigned short* volatile times;
    volatile unsigned short count;
    const unsigned short* volatile slots;
};
struct NativeTrackChannel {
    NativeTrackDefinition* volatile definition;
    volatile int cachedKey = -1;
    float* volatile values;
    volatile int selectedCount = 0;
    unsigned short* volatile selectedIndices = nullptr;
    const unsigned* volatile selectionIdentity = nullptr;
    volatile bool resetPending = false;
    volatile bool selectionReady = false;

    void SampleWords(unsigned timeWord, float* output);
    void SampleFourWords(unsigned timeWord, float* output);
    void EvaluateWords(unsigned timeWord, float* output, bool grouped);
    void EvaluateSelected(unsigned timeWord, float* output,
                          const unsigned* selection, bool grouped);
    // Selection storage is borrowed from the owner's allocator before use.
    void BuildSelection(const unsigned* selection, bool grouped);
    void SampleTimed(unsigned timeWord, float* output,
                     const unsigned* selection, bool grouped);
};
enum class TrackSamplingMode { Words, FourWords, TimedWords, TimedFourWords };
NativePoseChannel BindTrackPoseChannel(NativeTrackChannel& channel,
                                       TrackSamplingMode mode);
NativePoseChannel BindRotationPoseChannel(struct NativeRotationChannel& channel);
int FindChannelKey(const NativeTrackDefinition& definition, int cached,
                   unsigned timeWord);
void AccumulateQuantisedRange(const void* descriptor, unsigned first, int width,
    int applied, int wanted, const float* seed, float* output);
void AccumulateQuantisedGroups(const void* descriptor, int width, int applied,
    int wanted, const float* seed, float* output, int count,
    const unsigned short* selected);
void BlendQuantisedGroups(const void* descriptor, int width, int applied,
    int wanted, const float* seed, float* output, int count,
    const unsigned short* selected, const unsigned short* slots,
    const volatile float& weight);
void BlendQuantisedChannels(const void* descriptor, unsigned first, int total,
    int applied, int wanted, const float* seed, float* output, int width,
    const unsigned short* slots, const volatile float& weight);

struct NativePackedRotation {
    const unsigned char* volatile names;
    const unsigned short* volatile times;
    const unsigned short* volatile values;
    volatile unsigned short count;
    volatile unsigned char animated;
    volatile unsigned char constant;
};
struct NativeRotationChannel {
    NativePackedRotation* volatile clip;
    volatile unsigned short cachedKey = 0;
    volatile unsigned char scaleTime = 0;
    volatile unsigned char timeScale = 1;
    void* listenerOwner = nullptr;
    void (*listener)(void*,unsigned,void*,const unsigned*,bool,int,float) = nullptr;
    void Sample(unsigned timeWord, void* output, const unsigned* selection);
};
void SamplePackedRotation(const NativePackedRotation& clip, void* output,
    const unsigned* selection, bool interpolate, int frame, float blend);

struct NativeEventRecord {
    unsigned short schema;
    unsigned short stream;
    float time;
};
static_assert(sizeof(NativeEventRecord)==8);
struct NativeEventChannel {
    const NativeEventRecord* records;
    int count;
    void* owner;
    void (*fire)(void*, unsigned markWord, void* first, void* second,
                  const NativeEventRecord*);
    void Evaluate(unsigned whereWord, unsigned markWord, int* cursor,
                  float* played, void* first, void* second);
};
} // namespace nfs::anim
