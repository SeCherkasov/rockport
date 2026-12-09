#include "game/frontend/scripts/fekeytrack.h"

namespace nfs::math {
float* NFS_THISCALL PublishQuaternionProduct(const void* self, float* result,
                                           const float* right);
}

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));

volatile Word& WordAt(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(base) + offset);
}

const volatile Word& WordAt(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(
        reinterpret_cast<unsigned>(base) + offset);
}

void InitializeVectorSample(unsigned* frame, unsigned count) {
    while (count != 0) {
        --count;
        WordAt(frame, count * 4u) = 0u;
    }
}
}  // namespace

unsigned char FEKeyTrack::SetScalarBorrowed(KeyValuePacket& incoming) {
    int time = incoming.time;
    asm volatile("" : "+r"(time) : : "memory");
    unsigned char added = 0;
    if (time == -1) {
        const void* const value = incoming.value;
        WordAt(this, 0x18u) = WordAt(value, 0u);
    } else {
        void* const key = SelectWritableKey(time, added);
        const void* const value = incoming.value;
        const unsigned requested = WordAt(value, 0u);
        const unsigned base = WordAt(this, 0x18u);
        WordAt(key, 0x10u) = requested - base;
    }
    ClearFinishedFlag();
    return added;
}

unsigned FEKeyTrack::PrepareInverseBasis(unsigned (&inverse)[4]) {
    // Native 5C0BCC..C07 interleaves raw reads with three FLD/FCHS/FSTPS.
    // Explicit outputs define scratch without reading indeterminate C++ words.
    unsigned fourth;
    const void* const source = reinterpret_cast<const unsigned char*>(this) + 0x18u;
    asm volatile("movl 0(%4),%%eax\n\t"
                 "movl 4(%4),%%edx\n\t"
                 "movl %%eax,%1\n\t"
                 "flds %1\n\t"
                 "movl 8(%4),%%ecx\n\t"
                 "fchs\n\t"
                 "fstps %1\n\t"
                 "movl %%edx,%2\n\t"
                 "flds %2\n\t"
                 "movl 12(%4),%%edx\n\t"
                 "fchs\n\t"
                 "movl %%ecx,%3\n\t"
                 "fstps %2\n\t"
                 "flds %3\n\t"
                 "fchs\n\t"
                 "fstps %3"
                 : "=&d"(fourth), "=m"(inverse[0]), "=m"(inverse[1]),
                   "=m"(inverse[2])
                 : "r"(source)
                 : "eax", "ecx", "memory", "st");
    return fourth;
}

unsigned char FEKeyTrack::SetQuaternionBorrowed(KeyValuePacket& incoming) {
    int time = incoming.time;
    asm volatile("" : "+r"(time) : : "memory");
    unsigned char added = 0;
    if (time == -1) {
        const void* const value = incoming.value;
        for (unsigned offset = 0; offset != 16u; offset += 4u) {
            WordAt(this, 0x18u + offset) = WordAt(value, offset);
        }
    } else {
        void* const key = SelectWritableKey(time, added);
        unsigned inverse[4];
        const unsigned fourth = PrepareInverseBasis(inverse);
        // Native 5C0C0B reads the original basis word after the third FSTPS.
        const void* const basis = incoming.value;
        WordAt(inverse, 12u) = fourth;
        float placed[4];
        const float* const result = math::PublishQuaternionProduct(
            basis, placed, reinterpret_cast<const float*>(inverse));
        for (unsigned offset = 0; offset != 16u; offset += 4u) {
            WordAt(key, 0x10u + offset) = WordAt(result, offset);
        }
    }
    ClearFinishedFlag();
    return added;
}

unsigned char FEKeyTrack::MaterializeKeyBorrowed(volatile int& incoming) {
    const int time = incoming;
    void* const key = LookupKey(this, time);
    if (key == nullptr || WordAt(key, 0xcu) == static_cast<unsigned>(time)) {
        return 0;
    }
    unsigned frame[4];
    const unsigned char kind = static_cast<volatile FEKeyTrack*>(this)->field_0;
    switch (kind) {
    case 1: {
        // Native 5C1F56 samples into its original S+4 time word, not frame[].
        int* const scalar = const_cast<int*>(&incoming);
        Sample(this, time, scalar);
        return SetScalar(this, time, reinterpret_cast<const unsigned*>(scalar));
    }
    case 3:
        InitializeVectorSample(frame, 2u);
        Sample(this, time, frame);
        return SetVector2(this, time, reinterpret_cast<const float*>(frame));
    case 4:
        InitializeVectorSample(frame, 3u);
        Sample(this, time, frame);
        return SetVector3(this, time, reinterpret_cast<const float*>(frame));
    case 5:
        WordAt(frame, 0u) = 0u;
        WordAt(frame, 4u) = 0u;
        WordAt(frame, 8u) = 0u;
        WordAt(frame, 12u) = 0x3f800000u;
        Sample(this, time, frame);
        return SetQuaternion(this, time, reinterpret_cast<const float*>(frame));
    case 6:
        Sample(this, time, frame);
        return SetWords4(this, time, frame);
    default:
        return 0;
    }
}
}  // namespace nfs::frontend
