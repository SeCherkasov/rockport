#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned char NFS_THISCALL SoundAI_IsHighIntensity(void* self);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::nis {
}  // namespace nfs::nis



// PostState, zSpeech.obj.

// 0x00717DC0, 348 bytes. thiscall, bare `ret` -- the object arrives in ecx and
// there are no stack arguments.
//
// The body builds a twenty-byte record on its frame and hands it to 0x00713B20
// together with its length, two data addresses and the object itself. The
// record's five words, in the order the frame lays them out (the pointer handed
// over is `lea edx,[esp+0x14]` at 0x00717EFE, which is the lowest of them):
//
//     [0]  `[self+0xC]`, read after both virtual calls below
//     [1]  a code chosen by the whole middle of the function
//     [2]  1, or 2 when bit 11 of `[subject+0x54]` stands
//     [3]  the answer of the vtable slot at +0x34
//     [4]  the answer of the vtable slot at +0x38
//
// Word [1] is the one the frame leaves alone on two of its paths -- the
// out-of-range arm of the table jump at 0x00717DF7 and the sixth entry of the
// jump table -- so the record goes out with whatever that slot held. The array
// here is left uninitialised for the same reason; nothing in this function
// reads it back, only the callee does.
//
// The subject is the global at 0x00993CC8, and a null one is the guard the
// original opens with: `test esi,esi; je` at 0x00717DCA, and nothing at all
// happens then.
//
// The choice of code:
//
//   * 0x00715B90 answers a number; below 5.0f (0x008B0E5C) the code is 0x10.
//     `test ah,0x5` with `jnp` at 0x00717DE7 is a plain `<`, and an
//     incomparable answer takes the other side.
//   * otherwise `[subject+0x1E8]` picks an arm through two tables that were
//     read out of the image: a 128-byte index at 0x00717F34 and a six-entry
//     jump table at 0x00717F1C. Only eight of the 128 indices are not the
//     do-nothing sixth entry, and they are single bits:
//
//         1, 2 -> ask 0x00701510, code 2 when it says yes and 1 when it does not
//         4    -> code 8        8   -> code 0x10
//         16   -> code 4        32  -> code 4
//         64   -> code 2        128 -> code 8
//
//     A value above 128, or 0 and below, leaves the arm alone -- except that
//     0 and below take the long path below instead.
//   * `[subject+0x1E8]` not above zero (0x00717E3D) is the long path: if
//     0x00701510 says yes the code is 2; otherwise a sample from 0x0045DA70
//     is compared against 0.5f (0x008B0E70) with `test ah,0x41` and `jne`,
//     which puts only a strict "greater" on the falling-through side and sends
//     equal, less and incomparable to the counter tests. Greater looks at
//     `[subject+0x14C]` (code 4 when above zero) and `[subject+0x150]` (code 8
//     when above 0x3E8). Everything left asks the object at 0x00992718 for
//     three counts -- 0x9A, 0x3A, 0xB2 -- and answers 2 for the first one that
//     comes back above zero, 1 otherwise.

namespace nfs::audio {
namespace {

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

// 0x00715B90 ends on a bare `ret` with the subject in ecx and answers on the
// register stack; the instruction that takes the answer is `fcomp`, so the
// answer goes into work eighty bits wide and the signature says so.
using MeasureFn = long double NFS_THISCALL(void* self);

// 0x00701510 -- bare `ret`, subject in ecx, answer in al.
using AskFn = unsigned char NFS_THISCALL(void* self);

// 0x0045DA70 -- cdecl, one stack word, answer on the register stack; the
// argument the original pushes is the bit pattern of 1.0f.
using SampleFn = long double(float bound);

// The two vtable slots of our own object, thiscall with nothing on the stack.
using QueryFn = unsigned NFS_THISCALL(void* self);

// 0x00713B20 -- cdecl, five words, cleaned by `add esp,0x14`.

constexpr auto kFiveFloat = NFS_DATA_LOCATION(sharedFloatFive);
constexpr auto kHalfFloat = NFS_DATA_LOCATION(sharedFloatHalf);

constexpr unsigned kKindAt = 0x1e8u;
constexpr unsigned kFlagsAt = 0x54u;
constexpr unsigned kFirstCountAt = 0x14cu;
constexpr unsigned kSecondCountAt = 0x150u;

int Count(int key) {
    void* const object = &SharedSpeechHistory();
    return static_cast<::nfs::audio::Speech_EventHistory*>(object)->UseCount(
        static_cast<unsigned>(key));
}

// The long path, reached when `[subject+0x1E8]` is not above zero.
bool LongPath(void* subject, unsigned& code) {
    if (::nfs::Named<AskFn>(&::nfs::audio::SoundAI_IsHighIntensity)(subject) != 0) {
        code = 2u;
        return true;
    }

    const long double sample = ::nfs::Named<SampleFn>(&::nfs::math::RandomScaled)(1.0f);
    if (sample > Global<const float>(NFS_LOCATION_ADDRESS(kHalfFloat))) {
        if (At<int>(subject, kFirstCountAt) > 0) {
            code = 4u;
            return true;
        }
        if (At<int>(subject, kSecondCountAt) > 0x3e8) {
            code = 8u;
            return true;
        }
    }

    if (Count(0x9a) > 0) {
        code = 2u;
        return true;
    }
    if (Count(0x3a) > 0) {
        code = 2u;
        return true;
    }
    const int last = Count(0xb2);
    code = 1u;
    if (last > 0) {
        code = 2u;
    }
    return true;
}

}  // namespace

// 0x00717DC0. thiscall, bare `ret`.
void NFS_THISCALL PostState_717dc0(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    void* const subject = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (subject == nullptr) {
        return;
    }

    // Word [1] is deliberately left alone on the paths where the original
    // leaves its frame slot alone.
    unsigned record[5];

    const long double measured = ::nfs::CodeAt<MeasureFn>(0x00715b90u)(subject);
    if (measured < Global<const float>(NFS_LOCATION_ADDRESS(kFiveFloat))) {
        record[1] = 0x10u;
    } else {
        const int kind = At<int>(subject, kKindAt);
        if (kind <= 0) {
            LongPath(subject, record[1]);
        } else {
            switch (kind) {
                case 1:
                case 2:
                    record[1] =
                        ::nfs::Named<AskFn>(&::nfs::audio::SoundAI_IsHighIntensity)(subject) != 0 ? 2u : 1u;
                    break;
                case 4:
                case 128:
                    record[1] = 8u;
                    break;
                case 8:
                    record[1] = 0x10u;
                    break;
                case 16:
                case 32:
                    record[1] = 4u;
                    break;
                case 64:
                    record[1] = 2u;
                    break;
                default:
                    break;
            }
        }
    }

    const unsigned flags = At<unsigned>(subject, kFlagsAt);
    record[2] = ((flags >> 11) & 1u) != 0 ? 2u : 1u;
    record[3] = Slot<QueryFn>(self, 0x34u)(self);
    record[4] = Slot<QueryFn>(self, 0x38u)(self);
    record[0] = cop->field_c;

    reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x14u, reinterpret_cast<const void*>(record),
        reinterpret_cast<unsigned>(reinterpret_cast<void*>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_AttmptVehStp))), reinterpret_cast<unsigned>(reinterpret_cast<void*>(NFS_AT(bss_0099256C))), reinterpret_cast<void*>(self)));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00717dc0, nfs::audio::PostState_717dc0);
NFS_DIAGNOSTIC_CODE(0x00717dc0, nfs::audio::PostState_717dc0);
