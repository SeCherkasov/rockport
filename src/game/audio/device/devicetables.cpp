#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/string/formatting/formatter.h"
#include "game/audio/device/sound_playback_device.h"
#include "game/audio/streams/voice_stream_service.h"
#include "game/audio/voices/stream_voice_pool.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/field.h"
#include <bit>
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int FindChannel_823795(int value);
int LockedCursor_8225e1();
}  // namespace nfs::audio


// Declared here because the definitions live in a sibling file of the
// same wave; the original calls these by address, and hooking them
// would send an OriginalAt call back to us.

// A slice of the block that sits between 0x0081DA00 and 0x0081FA00.
//
// The functions here belong together because they share three globals and
// nothing else. 0x009C2188 is a byte the whole block tests first: while it is
// zero every entry point answers -10 and does nothing. 0x009C21F4 holds the
// base of a table of 0x90-byte records, counted by the signed word at
// 0x009C218C, and 0x009C1F44 holds a table of pointers indexed by a small
// handle. Everything below is either a walk over one of those tables, a small
// accessor on one of their records, or a forwarder that hands its arguments on
// with a constant appended.
//
// Two conventions of the original are kept verbatim rather than simplified.
// The record walks re-read both the base and the loop bound out of memory on
// every step, because the callee in the middle of the loop may move them. And
// the arithmetic that copies a value while preserving its sign bit is written
// as the original writes it -- exclusive-or against a mask, then the sign put
// back -- not as the assignment it amounts to.

namespace nfs::math {
template <unsigned Base, unsigned Flag>
void StoreIndexedAndFlag(unsigned index, float value, void* target);
}  // namespace nfs::math


namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
void ZeroFill_822050(void*, int);
}  // namespace nfs::audio


namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The pointer table at 0x009C1F44, indexed by a handle.
unsigned char* Channel(int handle) {
    return reinterpret_cast<unsigned char*>(StreamCallbackSlots()[handle]);
}

// The byte the whole block guards itself with.
bool Ready() { return Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) != 0; }

constexpr unsigned kRandomCounterWordCount = 6;
using RandomCounterWords = unsigned[kRandomCounterWordCount];
static_assert(sizeof(RandomCounterWords) == 0x18);

constinit RandomCounterWords randomCounterWords{};

volatile RandomCounterWords& AudioRandomCounter() {
    return randomCounterWords;
}

bool IncrementAndTest(volatile unsigned& word) {
    const unsigned updated = word + 1;
    word = updated;
    return updated != 0;
}



// The original computes on the x87 stack and then writes the result to a float
// of its own before it is used again. Rounding to single only at the end is not
// the same number: the store is what makes the difference visible, so it is
// kept rather than left to the compiler.
float ToSingle(float value) {
    volatile float rounded = value;
    return rounded;
}

// `fistp` under the running control word: to nearest, not toward zero, which
// is what a C cast would give.
int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

}  // namespace

// 0x0081E5EE. Zero while the block is not up, the answer of 0x008225E1 once it
// is. The original reaches it by a jump; the call is the same because
// 0x008225E1 takes no arguments.
int QueryOrZero_81e5ee() {
    if (!Ready()) {
        return 0;
    }
    return ::nfs::Named<int()>(&::nfs::audio::LockedCursor_8225e1)();
}

// 0x0081E5FF. Three arguments handed on to 0x0081C3D6 with a zero wedged in
// the middle and a two appended.
int Forward_81e5ff(int first, int second, int third) {
    return ::nfs::audio::StreamVoicePool::Start(first, second, 0, third, 2);
}

// 0x0081E618. Six arguments handed on to 0x0081C930 rotated by one -- the
// first becomes the sixth -- with a one appended.
int Forward_81e618(int first, int second, int third, int fourth, int fifth,
                   int sixth) {
    return VoiceStreamService::Open(reinterpret_cast<const signed char*>(second),
        third, fourth, reinterpret_cast<void*>(fifth), sixth,
        reinterpret_cast<void*>(first), 1);
}

// 0x0081EB3D. Seed the six words in address order. The x86 ADD wraps
// modulo 2^32 for every delta, including negative values.
void ShiftSix_81eb3d(int delta) {
    const volatile auto& seeds = AudioVoiceLaneState().counterSeeds;
    auto& counter = AudioRandomCounter();
    for (unsigned index = 0; index != kRandomCounterWordCount; ++index) {
        counter[index] = seeds[index] + static_cast<unsigned>(delta);
    }
}

// 0x0081EB58. Fold the words into one running sum from low to high,
// then increment the step word and ripple its wrap through the chain.
unsigned AdvanceCounter_81eb58() {
    auto& [topWord, fourthWord, thirdWord, secondWord, lowWord, stepWord] =
        AudioRandomCounter();
    const unsigned low = lowWord;
    const unsigned step = stepWord;
    const unsigned first = low + step;
    const unsigned carry = (first < step || first < low) ? 1u : 0u;

    const unsigned second = secondWord;
    lowWord = first;
    const unsigned running = first + second + carry;

    const unsigned third = thirdWord;
    const unsigned carrySecond = running < second ? 1u : 0u;
    secondWord = running;
    const unsigned nextRunning = running + third + carrySecond;

    const unsigned fourth = fourthWord;
    const unsigned carryThird = nextRunning < third ? 1u : 0u;
    thirdWord = nextRunning;
    const unsigned lastRunning = nextRunning + fourth + carryThird;

    const unsigned carryFourth = lastRunning < fourth ? 1u : 0u;
    fourthWord = lastRunning;
    topWord = topWord + (lastRunning + carryFourth);

    const unsigned top = topWord;
    const unsigned nextStep = step + 1;
    stepWord = nextStep;
    if (nextStep != 0 || IncrementAndTest(lowWord) ||
        IncrementAndTest(secondWord) || IncrementAndTest(thirdWord) ||
        IncrementAndTest(fourthWord)) {
        return top;
    }
    topWord = top + 1;
    return top + 1;
}

// 0x0081EF6F. Translate the caller's mode into the pair of bytes at +0x3F and
// +0x40. Modes one and eight both mean two; four, six and seven mean nothing
// at all.
int SetMode_81ef6f(void* target, int mode) {
    switch (mode) {
        case 0:
            At<unsigned char>(target, 0x3f) = 1;
            break;
        case 1:
        case 8:
            At<unsigned char>(target, 0x3f) = 2;
            break;
        case 2:
            At<unsigned char>(target, 0x3f) = 4;
            break;
        case 3:
            At<unsigned char>(target, 0x3f) = 5;
            At<unsigned char>(target, 0x40) = 1;
            break;
        default:
            break;
    }
    return 0;
}

// 0x0081F294. Emit one of the object's six floats, or all six.
//
// An index of -1 means the whole row, each float stored under its own index;
// any other index is first translated by 0x00823795. An object whose word at
// +0x20 is set is busy and answers -15.
int Emit_81f294(void* self, int index) {
    if (At<int>(self, 0x20) != 0) {
        return -15;
    }
    if (index != -1) {
        const int translated = ::nfs::Named<int(int)>(&::nfs::audio::FindChannel_823795)(index);
        ::nfs::math::StoreIndexedAndFlag<0x68u, 0x80u>(
            static_cast<unsigned>(translated),
            At<float>(self, 0x8 + index * 4), At<void*>(self, 0x28));
    } else {
        int step = 0;
        do {
            ::nfs::math::StoreIndexedAndFlag<0x68u, 0x80u>(
                static_cast<unsigned>(step),
                At<float>(self, 0x8 + step * 4), At<void*>(self, 0x28));
            ++step;
        } while (step < 6);
    }
    return 0;
}

// 0x0081F3EF. Whether `value` stands among the first `count` words of the
// table at 0x009C225C. The base goes through the barrier: at -O3 the walk
// would otherwise be unrolled into one absolute address per step.
int Contains_81f3efBody(int value, int count) {
    if (count <= 0) {
        return 0;
    }
    const short* const table = ::nfs::OpaqueAt<const short>(NFS_AT(bss_009C225C));
    int step = 0;
    do {
        if (table[step] == value) {
            return 1;
        }
        ++step;
    } while (step < count);
    return 0;
}

// The thunk. The original writes eax alone and never touches edx, and
// 0x0081F413 carries a live pointer through both of its calls -- it reads
// `[edx]` at 0x0081F48D and 0x0081F504. GCC takes edx for a temporary.
// See core/preserve.h.
NFS_KEEP_EDX_CDECL_R(2, int, Contains_81f3ef, (int, int), Contains_81f3efBody)

// 0x0081F81A. A quarter-wave table read as a whole one. The low byte of `code`
// is the step, bits eight and nine the quadrant: the first and third read the
// table at 0x0090BD38 forwards, the second and fourth read it backwards from
// its far end, and the last two answer the negation.
int WaveAt_81f81a(int code) {
    const int quadrant = (code >> 8) & 3;
    const int step = code & 0xff;
    if (quadrant == 0) {
        return *reinterpret_cast<const unsigned short*>(NFS_ADDR(AudioVoiceLaneState().quarterWave) + step * 2);
    }
    if (quadrant == 1) {
        return *reinterpret_cast<const unsigned short*>(NFS_ADDR(AudioVoiceLaneState().quarterWave[256]) - step * 2);
    }
    if (quadrant == 2) {
        return -static_cast<int>(
            *reinterpret_cast<const unsigned short*>(NFS_ADDR(AudioVoiceLaneState().quarterWave) + step * 2));
    }
    return -static_cast<int>(
        *reinterpret_cast<const unsigned short*>(NFS_ADDR(AudioVoiceLaneState().quarterWave[256]) - step * 2));
}

// 0x0081F9C2. Format into whatever the object at +0x00 points at, advancing it
// by what was written; with nothing there the text goes to 0x0085EB90 instead.
// A null format is not formatted at all.
int Format_81f9c2(void* self, const char* format, ...) {
    if (format == nullptr) {
        return 0;
    }
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    int written;
    char* const buffer = At<char*>(self, 0x0);
    if (buffer != nullptr) {
        written = ::nfs::str::format::PrintfFormatter::FormatBuffer(
            buffer, format, arguments);
        At<int>(self, 0x0) += written;
    } else {
        written = ::nfs::str::format::PrintfFormatter::FormatStandard(
            format, arguments);
    }
    __builtin_va_end(arguments);
    return written;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081e5ee, nfs::audio::QueryOrZero_81e5ee);
NFS_DIAGNOSTIC_CODE(0x0081e5ee, nfs::audio::QueryOrZero_81e5ee);
NFS_BIND_CODE(0x0081e5ff, nfs::audio::Forward_81e5ff);
NFS_DIAGNOSTIC_CODE(0x0081e5ff, nfs::audio::Forward_81e5ff);
NFS_BIND_CODE(0x0081e618, nfs::audio::Forward_81e618);
NFS_DIAGNOSTIC_CODE(0x0081e618, nfs::audio::Forward_81e618);
NFS_BIND_CODE(0x0081eb3d, nfs::audio::ShiftSix_81eb3d);
NFS_DIAGNOSTIC_CODE(0x0081eb3d, nfs::audio::ShiftSix_81eb3d);
NFS_BIND_CODE(0x0081eb58, nfs::audio::AdvanceCounter_81eb58);
NFS_DIAGNOSTIC_CODE(0x0081eb58, nfs::audio::AdvanceCounter_81eb58);
NFS_BIND_CODE(0x0081ef6f, nfs::audio::SetMode_81ef6f);
NFS_DIAGNOSTIC_CODE(0x0081ef6f, nfs::audio::SetMode_81ef6f);
NFS_BIND_CODE(0x0081f294, nfs::audio::Emit_81f294);
NFS_DIAGNOSTIC_CODE(0x0081f294, nfs::audio::Emit_81f294);
NFS_BIND_CODE(0x0081f3ef, nfs::audio::Contains_81f3ef);
NFS_DIAGNOSTIC_CODE(0x0081f3ef, nfs::audio::Contains_81f3ef);
NFS_BIND_CODE(0x0081f81a, nfs::audio::WaveAt_81f81a);
NFS_DIAGNOSTIC_CODE(0x0081f81a, nfs::audio::WaveAt_81f81a);
NFS_BIND_CODE(0x0081f9c2, nfs::audio::Format_81f9c2);
NFS_DIAGNOSTIC_CODE(0x0081f9c2, nfs::audio::Format_81f9c2);
