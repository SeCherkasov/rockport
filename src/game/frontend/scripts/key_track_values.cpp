#include "game/frontend/scripts/fekeytrack.h"

namespace nfs::frontend {
namespace {
template<class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

template<class T>
const volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(base) + offset);
}

// Native 5C0A36..58 keeps x/y wide while z rounds in private scratch;
// z then moves as bits before either direct x/y F32 publication.
void WriteVector3Delta(FEKeyTrack* track, const void* value, void* key) {
    unsigned roundedZ;
    asm volatile("flds 0(%1)\n\t"
                 "fsubs 0x18(%2)\n\t"
                 "flds 4(%1)\n\t"
                 "fsubs 0x1c(%2)\n\t"
                 "flds 8(%1)\n\t"
                 "fsubs 0x20(%2)\n\t"
                 "fstps %0\n\t"
                 "mov %0,%%ecx\n\t"
                 "fxch %%st(1)\n\t"
                 "mov %%ecx,0x18(%3)\n\t"
                 "fstps 0x10(%3)\n\t"
                 "fstps 0x14(%3)"
                 : "=m"(roundedZ)
                 : "r"(value), "r"(track), "r"(key)
                 : "ecx", "memory", "st", "st(1)", "st(2)");
}

// Native 5C0ABA..CB computes both wide differences before the first store.
void WriteVector2Delta(FEKeyTrack* track, const void* value, void* key) {
    asm volatile("flds 0(%0)\n\t"
                 "fsubs 0x18(%1)\n\t"
                 "flds 4(%0)\n\t"
                 "fsubs 0x1c(%1)\n\t"
                 "fxch %%st(1)\n\t"
                 "fstps 0x10(%2)\n\t"
                 "fstps 0x14(%2)"
                 : : "r"(value), "r"(track), "r"(key)
                 : "memory", "st", "st(1)");
}
}

unsigned char FEKeyTrack::SetVector3Borrowed(KeyValuePacket& incoming) {
    int time = incoming.time;
    asm volatile("" : "+r"(time) : : "memory");
    unsigned char added = 0;
    if (time == -1) {
        const void* const value = incoming.value;
        At<unsigned>(this, 0x18) = At<unsigned>(value, 0);
        At<unsigned>(this, 0x1c) = At<unsigned>(value, 4);
        At<unsigned>(this, 0x20) = At<unsigned>(value, 8);
    } else {
        void* const key = SelectWritableKey(time, added);
        const void* const value = incoming.value;
        WriteVector3Delta(this, value, key);
    }
    ClearFinishedFlag();
    return added;
}

unsigned char FEKeyTrack::SetVector2Borrowed(KeyValuePacket& incoming) {
    int time = incoming.time;
    asm volatile("" : "+r"(time) : : "memory");
    unsigned char added = 0;
    if (time == -1) {
        const void* const value = incoming.value;
        At<unsigned>(this, 0x18) = At<unsigned>(value, 0);
        At<unsigned>(this, 0x1c) = At<unsigned>(value, 4);
    } else {
        void* const key = SelectWritableKey(time, added);
        const void* const value = incoming.value;
        WriteVector2Delta(this, value, key);
    }
    ClearFinishedFlag();
    return added;
}

unsigned char FEKeyTrack::SetWords4Borrowed(KeyValuePacket& incoming) {
    int time = incoming.time;
    asm volatile("" : "+r"(time) : : "memory");
    unsigned char added = 0;
    if (time == -1) {
        const void* const value = incoming.value;
        At<unsigned>(this, 0x24) = At<unsigned>(value, 0xc);
        At<unsigned>(this, 0x20) = At<unsigned>(value, 8);
        At<unsigned>(this, 0x1c) = At<unsigned>(value, 4);
        At<unsigned>(this, 0x18) = At<unsigned>(value, 0);
    } else {
        void* const key = SelectWritableKey(time, added);
        const unsigned base2 = At<unsigned>(this, 0x20);
        const void* const value = incoming.value;
        const unsigned word2 = At<unsigned>(value, 8);
        const unsigned base1 = At<unsigned>(this, 0x1c);
        const unsigned delta2 = word2 - base2;
        const unsigned delta1 = At<unsigned>(value, 4) - base1;
        const unsigned word0 = At<unsigned>(value, 0);
        const unsigned word3 = At<unsigned>(value, 0xc);
        const unsigned delta0 = word0 - At<unsigned>(this, 0x18);
        const unsigned delta3 = word3 - At<unsigned>(this, 0x24);
        At<unsigned>(key, 0x14) = delta1;
        At<unsigned>(key, 0x10) = delta0;
        At<unsigned>(key, 0x1c) = delta3;
        At<unsigned>(key, 0x18) = delta2;
    }
    ClearFinishedFlag();
    return added;
}

}  // namespace nfs::frontend
