#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

struct StreamStripe {
    void* decoder;
    void* stream;
    void* block;
    unsigned unk_0c;
    unsigned unk_10;
    int index;
};

// Known prefix of table 899580 and its single/dual Ginsu derivatives. The
// native constructor does not establish the complete allocation size.
struct StreamBank {
    unsigned vtable;
    unsigned unk_04;
    unsigned char armed;
    unsigned char unk_09[3];
    void* unk_0c;
    void* readings;
    void* source;
    void* owner;
    unsigned short nodeReading;
    unsigned char unk_1e[6];
    unsigned unk_24;
    void* reverbNode;
    int wantedMode;
    void* sourceNode;
    void* record7;
    void* parameterSource;
    float pitchScale;
    void* settings;
    void* room;
    void* mode;
    unsigned char unk_4c;
    unsigned char unk_4d[3];
    unsigned unk_50;
    StreamStripe stripes[2];
    unsigned decayBits;

    StreamBank* Construct();
    void Destroy();
    StreamBank* Delete(const volatile unsigned& flags);
    void BindRecord(void* record);
    void Start();
    void AcquireNodes();
    void PublishParameters();
    void ReleaseStripes();
    void PublishReverb(void* firstNode);
    void PublishSource(void* firstNode);
};
static_assert(sizeof(StreamStripe) == 0x18);
static_assert(offsetof(StreamBank, readings) == 0x10);
static_assert(offsetof(StreamBank, nodeReading) == 0x1c);
static_assert(offsetof(StreamBank, reverbNode) == 0x28);
static_assert(offsetof(StreamBank, sourceNode) == 0x30);
static_assert(offsetof(StreamBank, pitchScale) == 0x3c);
static_assert(offsetof(StreamBank, stripes) == 0x54);
static_assert(offsetof(StreamBank, decayBits) == 0x84);

void* NFS_THISCALL ConstructStreamBank_4f5ce0(void* self);
void NFS_THISCALL DestructStreamBank_4f5d60(void* self);
void* NFS_THISCALL DeleteStreamBank_4f7ea0(void* self, unsigned flags);
void NFS_THISCALL BindStreamRecord_4dc5a0(void* self, void* record);
void NFS_THISCALL StartStreamBank_4dc650(void* self);
void NFS_THISCALL AcquireStreamNodes_4ee1c0(void* self);
void NFS_THISCALL PublishStreamParameters_4ee3e0(void* self);

}  // namespace nfs::audio
