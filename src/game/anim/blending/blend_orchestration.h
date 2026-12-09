#pragma once
#include "game/anim/skeleton/skeleton_pose.h"

namespace nfs::anim {
// Required resource bindings correspond to the original track's pose slot6,
// scalar slot8 and interval slot3. They retain the complete phase word.
struct BlendTrackBinding {
    void* owner;
    unsigned char (*pose)(void*, unsigned phase, void*, const unsigned*);
    unsigned char (*scalar)(void*, unsigned phase, float*);
    void (*interval)(void*, float from, float to, void*);
};
struct BlendClipEntry {
    const unsigned char* scalarRecord; // Key count is the U16 at +4.
};
struct BlendClipState {
    const BlendClipEntry* entries;
    void* optionalScalarTable;
    BlendTrackBinding* first;
    BlendTrackBinding* second;
    BlendTrackBinding* firstScalar;
    BlendTrackBinding* secondScalar;
    float weight;
    int index;
    SkeletonPoseView* skeleton;
    float firstOffset;
    float secondOffset;
    float firstScale;
    float secondScale;
    float rate;
    unsigned time;
    float localTimeOffset;
    int span;
    float rootTurn[4];
    unsigned char turnInitialized;
    void* scratch;
    // Resource acquisition/release and table seeking retain their owner.
    void* seekOwner;
    void (*seek)(void*, BlendClipState&, float position);
};
struct BlendWindowState {
    void* firstRecords;
    void* secondRecords;
    BlendTrackBinding* first;
    BlendTrackBinding* second;
    unsigned firstStart;
    unsigned secondStart;
    int index;
    float transform[16];
    unsigned end;
    unsigned length;
    float next;
};
unsigned char NoBlendedCurveSample(void*, float, float*);
bool SampleBlendedPair(BlendClipState&, unsigned time, void* pose);
bool BlendScalarSamples(BlendClipState&, unsigned phase, void* result);
bool SampleBlendedSamples(BlendClipState&, unsigned time, void* pose);
void StepBlendedSpans(BlendClipState&, int spans);
unsigned char BlendedHeading(BlendClipState&, unsigned first, unsigned second, float* result);
void BlendTracks(BlendWindowState&, BlendTrackBinding& first, unsigned firstStart, BlendTrackBinding& second,
                 unsigned secondStart, int index, float from, unsigned to, unsigned length);
void TurnBetweenRows(const void* first, const void* second, void* result);
void* ReadAndBlend(float ratio, unsigned** anchor, unsigned** source, void* destination, float* scratch);
} // namespace nfs::anim
