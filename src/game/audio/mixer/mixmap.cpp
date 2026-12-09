#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/mixer/mixmap_callbacks.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "core/hook.h"
#include "core/preserve.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/legacy/class_00898bbc.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// One run of the image, 0x004E0790 through 0x004E3940, taken as it stands.
//
// The addresses sit next to each other and nothing more binds them: a few flag
// setters around the bytes at 0x00914340, the arena hand-outs of an object that
// carves fixed-size records out of pre-sized arrays, two walks over a table of
// packed words, and the ramp arithmetic that the same object keeps beside them.
// They are written together because they were read together, not because they
// belong to one subsystem.
//
// Three things about the run decide most of the code below.
//
// The float-to-integer conversions are fistp, not casts. The original rounds
// under whatever control word the game is running with, and a cast would
// truncate. Where it wants a floor it rounds to nearest and steps back by the
// sign bit of what the rounding threw away -- a remainder of -0.0 steps back
// too, and that is deliberate on both sides.
//
// The hand-out functions each end with a conditional bump of the index they
// have just read. The flag that decides the bump is a byte on the stack, and
// the comparison against it stands several instructions before the branch with
// the record's own fields written in between; the fields are written on both
// paths, only the bump is conditional.
//
namespace nfs::math {
void* FindNearbyEntry(const float* point, float distance);
int NFS_THISCALL SampleIntegerRampBetween(const void* self, float position);
}  // namespace nfs::math


namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline unsigned Bits(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

// fistp, so the current rounding mode decides; a cast would truncate.
inline int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

// The sixteen bit form of the same instruction. The original keeps the answer
// in cx and never widens it, so only the low half is ever meant.
inline short RoundToShort(float value) {
    short result;
    __asm__ volatile("fistps %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

// The sound library lock protects the arena operations.
inline void Enter() { ::nfs::audio::AudioLibraryMutex::Enter(); }
inline void Leave() { ::nfs::audio::AudioLibraryMutex::Leave(); }

}  // namespace

// 0x004E0F50. Is there an entry within ten units of the point at 0x40? The
// original turns the pointer into a nought or a one through neg/sbb/neg rather
// than through a comparison.
int NFS_THISCALL HasNearby_4e0f50(void* self) {
    const float* const point = reinterpret_cast<const float*>(
        static_cast<unsigned char*>(self) + 0x40);
    return math::FindNearbyEntry(point, 10.0f) != nullptr ? 1 : 0;
}

// 0x004E0FE0. A float to an int under the running control word.
int RoundToInt_4e0fe0(float value) { return RoundToInt(value); }

// 0x004E1050. The sixteen bit conversion with the overflow answer replaced:
// fistp writes 0x8000 for a value that does not fit, and the original swaps
// that for the largest magnitude of the value's own sign. Only the low half of
// eax is ever set -- the original leaves the high half of its caller's alone,
// and every use of it reads cx.
short RoundToShort_4e1050(float value) {
    const short rounded = RoundToShort(value);
    if (static_cast<unsigned short>(rounded) != 0x8000u) {
        return rounded;
    }
    return static_cast<short>(0x7fffu + (Bits(value) >> 31));
}



// 0x004E1BD0. The five hundred and fifty third slot of the eighth table,
// counted with the ceiling of a constant: the original writes 552.0 into a
// stack slot, rounds it and steps forward by the sign of what the rounding
// left over. The number never changes; the shape does, and this is the shape.
void* Entry_4e1bd0() {
    unsigned char* const table =
        reinterpret_cast<unsigned char*>(::nfs::audio::StreamCallbackRegistry::StorageBytes(8));

    const unsigned literal = 0x440a0000u;
    float value;
    __builtin_memcpy(&value, &literal, sizeof value);

    const int rounded = RoundToInt(value);
    const float remainder = static_cast<float>(rounded) - value;
    const int index = rounded - (static_cast<int>(Bits(remainder)) >> 31);
    return table + static_cast<unsigned>(index) * 4u + 4u;
}







// 0x004E1D70. Give the handle at 0x1C back and forget the count at 0x24. A
// count of nought means there is nothing to give back.
void NFS_THISCALL Release_4e1d70(void* self) {
    if (At<int>(self, 0x24) == 0) {
        return;
    }
    Enter();
    ::nfs::audio::StreamCallbackRegistry::Reset(At<int>(self, 0x1c));
    Leave();
    At<int>(self, 0x24) = 0;
}











// 0x004E21D0. Five arguments into the five words at 0x00914400.
void StoreFive_4e21d0(int first, int second, int third, int fourth,
                      int fifth) {
    MixMapCallbacks::InstallRaw(first, second, third, fourth, fifth);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e0f50, nfs::audio::HasNearby_4e0f50);
NFS_DIAGNOSTIC_CODE(0x004e0f50, nfs::audio::HasNearby_4e0f50);
NFS_BIND_CODE(0x004e0fe0, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x004e0fe0, nfs::audio::RoundToInt_4e0fe0);
NFS_BIND_CODE(0x00862e9e, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x00862e9e, nfs::audio::RoundToInt_4e0fe0);
NFS_BIND_CODE(0x00862eab, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x00862eab, nfs::audio::RoundToInt_4e0fe0);
NFS_BIND_CODE(0x004e1050, nfs::audio::RoundToShort_4e1050);
NFS_DIAGNOSTIC_CODE(0x004e1050, nfs::audio::RoundToShort_4e1050);
NFS_BIND_CODE(0x004e1bd0, nfs::audio::Entry_4e1bd0);
NFS_DIAGNOSTIC_CODE(0x004e1bd0, nfs::audio::Entry_4e1bd0);
NFS_BIND_CODE(0x004e1d70, nfs::audio::Release_4e1d70);
NFS_DIAGNOSTIC_CODE(0x004e1d70, nfs::audio::Release_4e1d70);
NFS_BIND_CODE(0x004e21d0, nfs::audio::StoreFive_4e21d0);
NFS_DIAGNOSTIC_CODE(0x004e21d0, nfs::audio::StoreFive_4e21d0);
