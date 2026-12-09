#pragma once
#include <cstddef>
namespace nfs::anim {
// A process view of a clip: the original scalar header and records stay packed;
// relocated table references are native pointers supplied by the resource owner.
struct RotationClipView {
    const unsigned char* header;
    unsigned short* times;
    unsigned char* channelIds;
    unsigned char* payload;
    unsigned char* secondaryIds{};
    unsigned char* secondaryRecords{};
    float rotationRange;
};
struct SamplerAllocator {
    void* context;
    void* (*allocate)(void*,std::size_t);
};
struct DeltaQuaternionSampler {
    RotationClipView* clip;
    unsigned char* quantization{};
    unsigned char* frames{};
    int frameStride{};
    int cachedKey{-1};
    unsigned char* decoded{};
    unsigned char* secondaryIds{};
    unsigned char* secondaryRecords{};
    const SamplerAllocator* allocator;
};
struct DeltaRotationSampler {
    RotationClipView* clip;
    unsigned char* descriptors{};
    unsigned char* frames{};
    int frameStride{};
    int cachedKey{-1};
    unsigned char* decoded{};
    unsigned char* rightRotations{};
    unsigned char* leftRotations{};
    const SamplerAllocator* allocator;
};
struct PackedRotationSampler {
    RotationClipView* clip;
    const float* quantization;
    unsigned char* frames;
    int frameStride;
    int cachedKey{-1};
    int cachedNext{-1};
    unsigned char* decoded;
    unsigned char* next;
    const unsigned* lastMask{};
};
unsigned char SamplePackedRotation(PackedRotationSampler&,float time,void* pose,
                                   const unsigned* mask);
void PrepareDeltaQuaternion(DeltaQuaternionSampler&);
void PrepareDeltaRotation(DeltaRotationSampler&);
unsigned char SampleDeltaQuaternion(DeltaQuaternionSampler&,unsigned timeBits,
                                   void* pose,const unsigned* mask=nullptr);
unsigned char SampleDeltaRotation(DeltaRotationSampler&,unsigned timeBits,
                                 void* pose,const unsigned* mask=nullptr);
}
