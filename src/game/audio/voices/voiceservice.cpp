#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::math {
void RefreshRecordLevel(unsigned index);
}  // namespace nfs::math



// 0x0081BB45, cdecl, bare `ret` and no arguments -- the `push ecx` at
// 0x0081BB45 is MSVC's way of writing `sub esp,4` and the only frame slot the
// body touches, at 0x0081BB83 and 0x0081BB8D, is that local. One caller,
// 0x0082049E.
//
// The database keeps 390 bytes under this address; the body is 380. It ends
// at the `ret` on 0x0081BCC0, and what follows are two five-byte relays --
// `jmp 0x821A7B` at 0x0081BCC1 and `jmp 0x821A8A` at 0x0081BCC6 -- each an
// entry of its own. The boundary is noted in data/symbols.txt.
//
// One service pass over the sound library's voice records. 0x009C2190 counts
// the passes, 0x0081F025 is a hook that in this build is a bare `ret`, and the
// signed byte at 0x009C218A says how many of the function pointers at
// 0x009C2194 to call.
//
// Then every record: the count is the signed word at 0x009C218C, the table
// base the pointer at 0x009C21F4, and the stride 0x90 -- the original carries
// a byte offset in its local and adds 0x90 to it (0x0081BCAA) rather than
// multiplying, and re-reads both the base and the count on every turn.
//
// A record with anything but 1 in the byte at +0x6D is skipped whole.
//
// Two cursors advance and wrap: +0x6C against the limit at +0x6A, only for a
// record whose handle at +0x00 is not negative and whose +0x80 is set, and
// +0x6B against +0x69, for a record whose +0x7C is set. Both wraps are
// unsigned (`jb` at 0x0081BBB3 and 0x0081BBDE). The first also clears the word
// at +0x8A and re-tunes the record through 0x008219BB and 0x0081EFB2.
//
// The ramp at +0x30/+0x34/+0x38 is the delicate part.
//
//  * The entry test at 0x0081BBF0 is mask 0x44 with `jnp`: of the four
//    outcomes only "equal" leaves one bit of C3|C2 standing, so PF is clear
//    for "equal" alone and the jump past the ramp is taken exactly when +0x30
//    is zero. A not-a-number goes INTO the ramp, which is what `!= 0.0f` does
//    in C++ as well.
//  * `fst DWORD PTR [esi+0x38]` at 0x0081BBFE stores the sum and KEEPS it
//    wide in st(0); the two comparisons below are made on the wide value and
//    only the field is narrowed. Hence `long double` for the sum and a
//    volatile slot for the store.
//  * Which comparison is made depends on the sign of the step, and the two
//    are not each other's negation. 0x0081BC0F is mask 0x5 with `jp` on
//    "+0x30 against zero", that is `!(step < 0)`; on that side 0x0081BC1D is
//    mask 0x1 with `jne`, an ordinary `sum >= limit` that lets a
//    not-a-number through to the "no" side. On the other side 0x0081BC16 is
//    mask 0x41 with `jp`, which is `!(sum > limit)` -- `sum <= limit`, and a
//    not-a-number again falls to "no". Both are written the plain way and
//    agree with the original on every input including NaN.
//  * The clamp copies +0x34 into +0x38 as a raw word (`mov`, 0x0081BC2A)
//    while the code around reads the same field as a float, so it goes
//    through ::nfs::StoreWord; +0x30 takes a literal zero from `fldz`, not
//    the cell at 0x00890968.
//  * The last test, 0x0081BC38, is mask 0x5 with `jnp`, the ordinary reading:
//    `+0x38 < 0`, a not-a-number staying on the "no" side.
//
// The countdown at 0x0081BC3D drops +0x44 by one and adds the step at +0x3C
// into the accumulator at +0x40. When the countdown reaches zero the next
// entry of the eight-byte table at +0x70 is taken, indexed by the SIGNED byte
// at +0x5D (`movsx` at 0x0081BC6B), and a table exhausted -- +0x5D no longer
// below +0x5C, compared signed -- stops the voice through 0x0081F39D. A
// negative length becomes 0x7FFFFFFF before it is divided by.
//
// A record that changed anything is republished through 0x008218A0 and
// 0x0081D7A4; a stopped one is not.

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

// The cell, not the value.
float Constant(unsigned address) { return Global<const float>(address); }

using VoidFn = void();


// 0x0081EFB2 and 0x0081F39D, ours since audio/devicetables.cpp: cdecl, one
// word each.

// 0x008218A0, ours since math/geom.cpp: cdecl, one word.
using LevelFn = void(unsigned index);

// 0x0081D7A4, ours since audio/sndsetup.cpp: cdecl, one word.
using SlotsFn = void(int index);

}  // namespace

void ServiceVoiceRecords_81bb45() {
    Global<uint32_t>(NFS_ADDR(AudioCallbackState().library.serviceTicks)) += 1u;

    // 0x0081F025 is a single `ret` in this build; it is still a call.
    ::nfs::CodeAt<VoidFn>(0x0081f025u)();

    for (int hook = 0; hook < Global<signed char>(NFS_ADDR(AudioCallbackState().library.voiceServiceHookCount)); ++hook) {
        Global<VoidFn*>(NFS_ADDR(AudioCallbackState().voiceServiceHooks) + static_cast<unsigned>(hook) * 4u)();
    }

    if (Global<short>(NFS_ADDR(AudioCallbackState().library.voiceCount)) <= 0) {
        return;
    }

    unsigned offset = 0u;
    int index = 0;
    do {
        unsigned char* const record =
            Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + offset;

        if (At<unsigned char>(record, 0x6d) == 1) {
            if (At<int>(record, 0x0) >= 0 && At<int>(record, 0x80) != 0) {
                ++At<unsigned char>(record, 0x6c);
                if (At<unsigned char>(record, 0x6c) >=
                    At<unsigned char>(record, 0x6a)) {
                    At<unsigned char>(record, 0x6c) = 0;
                }
                At<unsigned short>(record, 0x8a) = 0;
                VoiceDescriptionTable::RecomputePitch(index);
                VoiceDescriptionTable::RetuneMembers(index);
            }

            int changed = 0;
            if (At<int>(record, 0x7c) != 0) {
                ++At<unsigned char>(record, 0x6b);
                changed = 1;
                if (At<unsigned char>(record, 0x6b) >=
                    At<unsigned char>(record, 0x69)) {
                    At<unsigned char>(record, 0x6b) = 0;
                }
            }

            bool spent = false;
            if (At<float>(record, 0x30) != Constant(NFS_AT(sharedFloatZero))) {
                const long double sum =
                    static_cast<long double>(At<float>(record, 0x38)) +
                    At<float>(record, 0x30);
                volatile float narrowed = sum;
                At<float>(record, 0x38) = narrowed;
                changed = 1;

                const float limit = At<float>(record, 0x34);
                const bool reached =
                    !(At<float>(record, 0x30) < Constant(NFS_AT(sharedFloatZero)))
                        ? (sum >= limit)
                        : (sum <= limit);
                if (reached) {
                    const unsigned held = At<unsigned>(record, 0x34);
                    At<float>(record, 0x30) = 0.0f;
                    ::nfs::StoreWord(record, 0x38, held);
                }

                spent = At<float>(record, 0x38) < Constant(NFS_AT(sharedFloatZero));
            }

            if (spent) {
                ::nfs::audio::VoiceDescriptionTable::StopGroup(At<int>(record, 0x0));
            } else {
                --At<int>(record, 0x44);
                const int step = At<int>(record, 0x3c);
                const int left = At<int>(record, 0x44);
                if (step != 0) {
                    At<int>(record, 0x40) += step;
                    changed = 1;
                }

                bool exhausted = false;
                if (left == 0) {
                    ++At<signed char>(record, 0x5d);
                    const int at = At<signed char>(record, 0x5d);
                    if (at < At<signed char>(record, 0x5c)) {
                        // The default envelope's next target is the object
                        // representation of the live copy callback.
                        using EnvelopeWord = unsigned __attribute__((may_alias));
                        const unsigned address = At<unsigned>(record, 0x70) +
                            static_cast<unsigned>(at) * 8u;
                        const auto* const entry =
                            reinterpret_cast<const volatile EnvelopeWord*>(address);
                        const int duration = __builtin_bit_cast(int, entry[0]);
                        At<int>(record, 0x44) = duration;
                        if (duration < 0) {
                            At<int>(record, 0x44) = 0x7fffffff;
                        }
                        const unsigned target = entry[1] << 16;
                        const int delta = __builtin_bit_cast(int, target - At<unsigned>(record, 0x40));
                        At<int>(record, 0x3c) = delta / At<int>(record, 0x44);
                    } else {
                        exhausted = true;
                    }
                }

                if (exhausted) {
                    ::nfs::audio::VoiceDescriptionTable::StopGroup(At<int>(record, 0x0));
                } else if (changed != 0) {
                    ::nfs::Named<LevelFn>(&::nfs::math::RefreshRecordLevel)(
                        static_cast<unsigned>(index));
                    ::nfs::Named<SlotsFn>(&::nfs::audio::VoiceDescriptionTable::PublishSlots)(index);
                }
            }
        }

        offset += 0x90u;
        ++index;
    } while (index < Global<short>(NFS_ADDR(AudioCallbackState().library.voiceCount)));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081bb45, nfs::audio::ServiceVoiceRecords_81bb45);
NFS_DIAGNOSTIC_CODE(0x0081bb45, nfs::audio::ServiceVoiceRecords_81bb45);
