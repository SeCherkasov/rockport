#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/pan_table_storage.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::sweep16 {
void SinCosOfRatio_81fb38(float* answer, float high, float low, float position);
}  // namespace nfs::sweep16



// 0x0081FB87, 733 bytes, cdecl over a bare `ret` at 0x0081FE63 and no
// arguments at all: nothing in the body reads [ebp+0x8] or past it. Two
// callers, 0x0081B841 and 0x0081E874; sweep16.cpp already reaches it by
// address from 0x0081FA95.
//
// It builds the byte tables the mixer pans through. One block of
// speakers * 256 bytes is cut out of the arena (0x0081E9E7 at 0x0081FBA0) and
// its 256-byte slices are handed to the pointers at 0x009C226C -- one per
// speaker -- under the lock at 0x0081BCCB.
//
// Then 256 turns, one per byte of angle. The angle itself is that byte times
// 256 taken through 0x00894958, which is 360/65536 exactly, so the turn is a
// whole circle in degrees: 0 to 358.59375 in steps of 1.40625. The `fstp` at
// 0x0081FBF7 is what makes it a float, and everything downstream reads the
// slot back (0x0081FC2D, 0x0081FD44, 0x0081FDBA), which is why the rounding is
// forced here rather than left to the compiler.
//
// A single speaker gets 0x7F and nothing else (0x0081FC01). Otherwise every
// speaker's byte for this angle is cleared first (0x0081FC10) and then one or
// two of them are filled.
//
// The bounds are the floats at 0x009C1FC0, indexed from one: 0x009C1FC4 is
// bound 1, 0x009C1FC8 bound 2, and the one at the speaker count closes the
// circle. Three shapes, and each ends in the same pair of bytes -- the two
// answers of 0x0081FB38, each multiplied by the 255.0 at 0x00899DD8, rounded
// where the original's `fstp` rounds it and then taken to an integer by
// `fistp`, which rounds to nearest rather than toward zero:
//
//   Angle at or before bound 1 (0x0081FC3B, mask 0x41 with `jp`: only "above"
//   leaves C3 and C0 both clear, so the jump takes "above" and unordered
//   together and the fall-through is exactly `angle <= bound`). With five
//   speakers or more the pair is bounds 1 and 2 and lands in speakers 0 and 1;
//   with fewer it is bound 1 against the closing bound carried backwards
//   through 360 (0x0081FCB0) and lands in speakers 0 and last.
//
//   Angle at or after the closing bound (0x0081FD36, mask 0x1 with `jne`: C0
//   alone is set by "below" and by unordered, so the jump discards both and
//   the fall-through is plain `angle >= bound`). Both the angle and the bound
//   are carried backwards through 360 before the call (0x0081FD3B,
//   0x0081FD54), and the pair lands in speakers 0 and last.
//
//   Otherwise the bands are walked (0x0081FDB0) and the one the angle falls
//   into -- at or after its lower bound, at or before its upper -- fills that
//   speaker and the next. Both tests are the same two idioms again, so an
//   angle that is not a number fills nothing.
//
// The speaker count at 0x009C205F is re-read at every use the original re-reads
// it at (0x0081FBDB, 0x0081FC1B, 0x0081FC27, 0x0081FD12, 0x0081FE42).

namespace nfs::audio {
constinit PanTableRows panTableRows{};
constinit PanTableAngles panTableAngles{};

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

int Speakers() {
    return static_cast<int>(Global<const unsigned char>(NFS_ADDR(AudioSettingsState().page.format.firstChannels)));
}

// The bound array at 0x009C1FC0 is indexed from one throughout.
float Bound(int index) {
    if (index == 0) return __builtin_bit_cast(float, StreamCallbackSlots()[31]);
    if (index == 6 || index == 7) {
        // The retail walk can read the neighboring format words as float bits.
        const unsigned address = index == 6 ? NFS_AT(bss_009C1FD8) : NFS_AT(bss_009C1FDC);
        float value;
        __builtin_memcpy(&value, reinterpret_cast<const void*>(address), sizeof(value));
        return value;
    }
    return PanAngles()[index - 1];
}

unsigned char*& Channel(int index) {
    return PanRows()[index];
}

// The original stores to a float of its own before reading the value again;
// naming the type is not enough at -O3.
float ToSingle(float value) {
    volatile float rounded = value;
    return rounded;
}

// `fistp` under the running control word: to nearest, not toward zero.
int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

// 0x0081BCCB and 0x0081BCD9, the lock pair, still the game's.
using LockFn = int ();
using UnlockFn = int();

// 0x0081E9E7, ours (devicetables.cpp).

// 0x0081FB38, ours (audio/sincosofratio.cpp). The first argument is the answer
// pair; the three floats are pushed as [esp], [esp+4] and [esp+8].
using SinCosFn = void(float* answer, float high, float low, float position);

// The two answers, scaled and rounded exactly where the original does it.
void Publish(const float* answer, int firstSpeaker, int secondSpeaker,
             int angleIndex) {
    const float scale = Global<const float>(NFS_AT(sharedUnsignedByteMaximum));
    const int first = RoundToInt(ToSingle(answer[0] * scale));
    Channel(firstSpeaker)[angleIndex] = static_cast<unsigned char>(first);
    const int second = RoundToInt(ToSingle(answer[1] * scale));
    Channel(secondSpeaker)[angleIndex] = static_cast<unsigned char>(second);
}

// `fld 360.0; fsub x; fmul -1.0` -- the circle read backwards. Both constants
// come out of the image, which is also what keeps the pair from folding.
float Mirrored(float value) {
    return (Global<const float>(NFS_AT(sharedDegreesPerTurn)) - value) *
           Global<const float>(NFS_AT(earlySharedFloatNegativeOne));
}

}  // namespace

void BuildPanTables_81fb87() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const arena =
        ::nfs::audio::AudioRecordArena::Allocate(Speakers() << 8);
    Global<void*>(NFS_AT(bss_009C2284)) = arena;
    ::nfs::audio::AudioLibraryMutex::Leave();

    {
        const int count = Speakers();
        unsigned char* slice = static_cast<unsigned char*>(arena);
        for (int i = 0; i < count; ++i) {
            Channel(i) = slice;
            slice += 0x100;
        }
    }

    for (int step = 0; step < 0x100; ++step) {
        const float angle =
            ToSingle(static_cast<long double>(step << 8) *
                     Global<const float>(NFS_AT(packedAngleDegreesPerUnit)));

        if (Speakers() == 1) {
            Channel(0)[step] = 0x7f;
            continue;
        }

        for (int i = 0; i < Speakers(); ++i) {
            Channel(i)[step] = 0;
        }

        const int count = Speakers();
        float answer[2] = {0.0f, 0.0f};

        if (angle <= Bound(1)) {
            if (count >= 5) {
                ::nfs::Named<SinCosFn>(&::nfs::sweep16::SinCosOfRatio_81fb38)(answer, Bound(1),
                                                     Bound(2), angle);
                Publish(answer, 0, 1, step);
            } else {
                ::nfs::Named<SinCosFn>(&::nfs::sweep16::SinCosOfRatio_81fb38)(
                    answer, Bound(1), Mirrored(Bound(count)), angle);
                Publish(answer, 0, Speakers() - 1, step);
            }
        } else if (angle >= Bound(count)) {
            ::nfs::Named<SinCosFn>(&::nfs::sweep16::SinCosOfRatio_81fb38)(
                answer, Bound(1), Mirrored(Bound(count)), Mirrored(angle));
            Publish(answer, 0, Speakers() - 1, step);
        } else if (count > 0) {
            for (int band = 0; band < Speakers(); ++band) {
                if (!(angle >= Bound(band + 1))) {
                    continue;
                }
                if (!(angle <= Bound(band + 2))) {
                    continue;
                }
                ::nfs::Named<SinCosFn>(&::nfs::sweep16::SinCosOfRatio_81fb38)(
                    answer, Bound(band + 1), Bound(band + 2), angle);
                Publish(answer, band, band + 1, step);
            }
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081fb87, nfs::audio::BuildPanTables_81fb87);
NFS_DIAGNOSTIC_CODE(0x0081fb87, nfs::audio::BuildPanTables_81fb87);
