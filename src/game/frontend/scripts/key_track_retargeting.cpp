#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/scripts/fescript.h"

namespace nfs::math {
float* NFS_THISCALL PublishQuaternionProduct(const void* self, float* result,
                                            const float* other);
void NormaliseQuaternionInPlace(float* quaternion);
}

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));

template<class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(base) + offset);
}

template<class T>
const volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// Native 5BDF38..65: x/y stay wide; z rounds before the base additions.
void AddVector3Delta(FEKeyTrack* track, const void* target, float* sample) {
    asm volatile("flds 0(%0)\n\t"
                 "fsubs 0(%1)\n\t"
                 "flds 4(%0)\n\t"
                 "fsubs 4(%1)\n\t"
                 "flds 8(%0)\n\t"
                 "fsubs 8(%1)\n\t"
                 "fstps 8(%1)\n\t"
                 "fxch %%st(1)\n\t"
                 "fadds 0x18(%2)\n\t"
                 "fstps 0x18(%2)\n\t"
                 "fadds 0x1c(%2)\n\t"
                 "fstps 0x1c(%2)\n\t"
                 "flds 8(%1)\n\t"
                 "fadds 0x20(%2)\n\t"
                 "fstps 0x20(%2)"
                 : : "r"(target), "r"(sample), "r"(track)
                 : "memory", "st", "st(1)", "st(2)");
}

// Native 5BDFD0..E8 computes both wide differences before publishing x.
void AddVector2Delta(FEKeyTrack* track, const void* target, float* sample) {
    asm volatile("flds 0(%0)\n\t"
                 "fsubs 0(%1)\n\t"
                 "flds 4(%0)\n\t"
                 "fsubs 4(%1)\n\t"
                 "fxch %%st(1)\n\t"
                 "fadds 0x18(%2)\n\t"
                 "fstps 0x18(%2)\n\t"
                 "fadds 0x1c(%2)\n\t"
                 "fstps 0x1c(%2)"
                 : : "r"(target), "r"(sample), "r"(track)
                 : "memory", "st", "st(1)");
}

// The target word is read between the first FLD and FCHS, then held.
float* ConjugateSample(float* sample, KeyValuePacket& incoming) {
    float* target;
    asm volatile("flds 0(%1)\n\t"
                 "mov 4(%2),%0\n\t"
                 "fchs\n\t"
                 "fstps 0(%1)\n\t"
                 "flds 4(%1)\n\t"
                 "fchs\n\t"
                 "fstps 4(%1)\n\t"
                 "flds 8(%1)\n\t"
                 "fchs\n\t"
                 "fstps 8(%1)"
                 : "=&r"(target) : "r"(sample), "r"(&incoming)
                 : "memory", "st");
    return target;
}

void CopyQuaternionWords(void* destination, const void* source) {
    At<Word>(destination, 0) = At<Word>(source, 0);
    At<Word>(destination, 4) = At<Word>(source, 4);
    At<Word>(destination, 8) = At<Word>(source, 8);
    At<Word>(destination, 12) = At<Word>(source, 12);
}
}

unsigned char FEKeyTrack::FinishRetargeting() {
    const unsigned char flags = At<unsigned char>(this, 3) & 0x7fu;
    At<unsigned char>(this, 3) = flags;
    return flags;
}

unsigned char FEKeyTrack::RetargetScalarBorrowed(KeyValuePacket& incoming) {
    const int time = incoming.time;
    // Native sampling overwrites the original incoming time word itself.
    Sample(this, time, const_cast<int*>(&incoming.time));
    const void* const target = incoming.value;
    const unsigned desired = At<Word>(target, 0);
    const unsigned sampled = static_cast<unsigned>(incoming.time);
    const unsigned base = At<Word>(this, 0x18);
    At<Word>(this, 0x18) = base + (desired - sampled);
    return FinishRetargeting();
}

unsigned char FEKeyTrack::RetargetVector3Borrowed(KeyValuePacket& incoming) {
    float sample[3];
    // Native publishes scratch as integer words before sampling.
    At<Word>(sample, 8) = 0u;
    At<Word>(sample, 4) = 0u;
    At<Word>(sample, 0) = 0u;
    Sample(this, incoming.time, sample);
    const void* const target = incoming.value;
    AddVector3Delta(this, target, sample);
    return FinishRetargeting();
}

unsigned char FEKeyTrack::RetargetVector2Borrowed(KeyValuePacket& incoming) {
    float sample[2];
    At<Word>(sample, 4) = 0u;
    At<Word>(sample, 0) = 0u;
    Sample(this, incoming.time, sample);
    const void* const target = incoming.value;
    AddVector2Delta(this, target, sample);
    return FinishRetargeting();
}

unsigned char FEKeyTrack::RetargetWords4Borrowed(KeyValuePacket& incoming) {
    unsigned sample[4];
    // Native unknown interpolation leaves private scratch words opaque.
    asm volatile("" : "=m"(sample));
    Sample(this, incoming.time, sample);
    const void* const target = incoming.value;
    const unsigned word2 = At<Word>(target, 8);
    const unsigned word1 = At<Word>(target, 4);
    const unsigned delta2 = word2 - sample[2];
    const unsigned delta1 = word1 - sample[1];
    const unsigned word0 = At<Word>(target, 0);
    const unsigned word3 = At<Word>(target, 12);
    const unsigned delta0 = word0 - sample[0];
    const unsigned delta3 = word3 - sample[3];
    const unsigned base2 = At<Word>(this, 0x20);
    const unsigned base1 = At<Word>(this, 0x1c);
    const unsigned base0 = At<Word>(this, 0x18);
    At<Word>(this, 0x1c) = base1 + delta1;
    const unsigned base3 = At<Word>(this, 0x24);
    At<Word>(this, 0x20) = base2 + delta2;
    At<Word>(this, 0x18) = base0 + delta0;
    At<Word>(this, 0x24) = base3 + delta3;
    return FinishRetargeting();
}

unsigned char FEKeyTrack::RetargetQuaternionBorrowed(KeyValuePacket& incoming) {
    float sample[4];
    At<Word>(sample, 0) = 0u;
    At<Word>(sample, 4) = 0u;
    At<Word>(sample, 8) = 0u;
    At<Word>(sample, 12) = 0x3f800000u;
    float product[4];
    Sample(this, incoming.time, sample);
    float* const target = ConjugateSample(sample, incoming);
    const float* result = math::PublishQuaternionProduct(target, product, sample);
    CopyQuaternionWords(target, result);
    auto* const base = reinterpret_cast<float*>(&field_18);
    result = math::PublishQuaternionProduct(target, product, base);
    CopyQuaternionWords(target, result);
    math::NormaliseQuaternionInPlace(target);
    CopyQuaternionWords(base, target);
    return FinishRetargeting();
}

unsigned char NFS_THISCALL FEScript::RetargetTrackVector3(
    FEScript* self, int time, int index, const float* target) {
    const unsigned offset = static_cast<unsigned>(index) * 0x38u;
    auto* const track = reinterpret_cast<FEKeyTrack*>(
        static_cast<unsigned char*>(At<void*>(self, 0x20)) + offset);
    unsigned char flags = FEKeyTrack::RetargetVector3(track, time, target);
    // The native caller creates separate outgoing words before the call.
    asm volatile("" : "+r"(flags) : : "memory");
    return flags;
}

}  // namespace nfs::frontend
