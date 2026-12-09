#include "game/audio/state/audio_clock_state.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Restart, EA library unit 22.

// Batch 15, thirty-third file.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

// Two of the tables below can come out empty, and the original reads through
// them anyway. Sending the pointer through the barrier keeps the compiler from
// deciding that a load which cannot legally be null tells it something.
inline void* Opaque(void* place) {
    void* held = place;
    __asm__("" : "+r"(held));
    return held;
}

// The bank is read afresh after every call, exactly as the original reads it:
// what stands there is not ours to assume unchanged across one.
inline void* Bank() {
    return Global<void*>(::nfs::audio::ActiveBankAddress());
}

// The word at +4 of a voice is read as a signed index and written as a whole
// word, which would be one field and two types at one address. It is kept a
// word throughout and the index taken out of it by a cast.
inline int IndexOf(unsigned raw) {
    return static_cast<short>(raw);
}

// Five bits out of the middle of the settings word, taken signed: the shift up
// and the arithmetic shift down are what sign-extend them.
inline int Level(unsigned settings) {
    return (static_cast<int>(settings) << 7) >> 27;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0082FF80 -- put one voice back on its sample and work out how loud it is
// allowed to be.
//
// cdecl, bare `ret`, one stack argument: the voice. The answer is zero when all
// went well, -9999 when the voice is too far off to be worth starting, and
// otherwise whatever the owner's own handler at +0x28 makes of it -- that one
// takes five arguments and clears them itself.
//
// A negative index means there is no sample: the voice is reset to silence and
// nothing else happens.
//
// Otherwise the index is turned into a record twice over -- once for the voice
// and once for the record that one points at -- through the pair of tables at
// +0x18 and +0x1C of the bank, the second a run of words that index the first.
// The two figures at +0x64 and +0x68 come out of the run at +0x3C, divided down
// by the channel count and by the block size where the record carries one.
//
// The rest is the distance work, and it happens only for a voice marked
// 0x8000000. Two more marks live in the word at +0xC of the record the voice
// points at: bit 1 says the distance matters, bit 2 the block size. A voice
// already at its quietest hands the work to 0x0082FB80 and gives up its turn;
// one that is not is checked against the near and far limits, and a voice
// beyond half the far one is refused outright.
int Restart_82ff80(void* voice) {
    using ProbeFn = void(void*, void*);
    using MeasureFn = unsigned(int, void*, void*, void*);
    // Thiscall, not stdcall: the original loads the owner into ecx at
    // 0x0083023E -- `mov ecx,DWORD PTR [esi+0x12c]` -- takes the vtable out of
    // it on the next instruction and carries it in ecx through five pushes to
    // `call DWORD PTR [edx+0x28]`. The slot behind it is 0x0082B4A0, whose very
    // first read is `[ecx+0x10c]`. Declared without the object, our call left in
    // ecx whatever GCC had there and the callee read off it. `ret 0x14` is
    // unchanged -- thiscall pops the same five stack arguments.
    using HandleFn = int NFS_THISCALL(void* owner, int, unsigned, int, int,
                                      unsigned);

    const int active = At<int>(Bank(), 0);
    void* listener = nullptr;
    if (active >= 0) {
        listener =
            At<void*>(Bank(), 0x40u + static_cast<unsigned>(active) * 4u);
    }

    const int which = IndexOf(At<unsigned>(voice, 4));
    if (which < 0) {
        At<unsigned>(voice, 4) |= 0xffffu;
        At<unsigned>(voice, 8) |= 0x1f00000u;
        At<void*>(voice, 0x60) = nullptr;
        At<int>(voice, 0x78) = -1;
        return 0;
    }

    void* const records = At<void*>(Bank(), 0x18);
    const unsigned short* const order =
        static_cast<const unsigned short*>(At<void*>(Bank(), 0x1c));

    void* sample = nullptr;
    if (which >= 0 && which <= At<unsigned short>(records, 0x12)) {
        sample = static_cast<unsigned char*>(records) +
                 order[static_cast<unsigned>(which)] * 4u;
    }
    sample = Opaque(sample);

    // The second step through the same pair of tables, by the index the record
    // itself carries. The masked value cannot be negative, so the low guard the
    // compiler left standing here is never taken.
    const unsigned again = At<unsigned>(sample, 8) & 0xffffu;
    void* placed = nullptr;
    if (static_cast<int>(again) <= At<unsigned short>(records, 0x12)) {
        placed = static_cast<unsigned char*>(records) + order[again] * 4u;
    }
    placed = Opaque(placed);
    At<void*>(voice, 0x60) = placed;

    const int slot = At<short>(sample, 0);
    const unsigned span = At<unsigned>(
        At<void*>(Bank(), 0x3c), static_cast<unsigned>(slot) * 8u - 4u);
    At<unsigned>(voice, 0x68) = span;
    At<unsigned>(voice, 0x64) = span;

    const unsigned channels = At<unsigned char>(sample, 7);
    if (channels != 0) {
        At<unsigned>(voice, 0x68) = span / channels;
    }

    if ((At<unsigned>(sample, 4) & 0xf00000u) != 0) {
        At<unsigned>(voice, 0x64) =
            span / (((At<unsigned>(sample, 4) >> 0x14) & 0xfu) *
                    At<unsigned char>(sample, 7));
    }

    unsigned length = span;
    int reach = 0;

    const unsigned opening = At<unsigned>(voice, 8);
    if ((opening & 0x8000000u) == 0) {
        At<unsigned>(voice, 8) = opening | 0x1f00000u;
    } else {
        const bool elsewhere = listener != nullptr && listener != voice;

        const unsigned listens = At<unsigned>(placed, 0xc);
        const bool byDistance = (listens & 1u) != 0 && elsewhere;
        const bool byBlock = (listens & 2u) != 0;

        unsigned char probe[0x1c];
        At<unsigned>(probe, 0x10) = 0;
        At<unsigned>(probe, 4) = 0;
        unsigned away = 0;
        if (elsewhere) {
            ::nfs::CodeAt<ProbeFn>(0x0082fa40u)(listener, probe);
            away = At<unsigned>(probe, 0x10);
        }

        unsigned settings = At<unsigned>(voice, 8);
        reach = Level(settings);

        bool refused = false;
        if (reach < 0) {
            if ((At<unsigned char>(At<void*>(voice, 0x60), 0xb) & 0x30u) != 0 &&
                elsewhere) {
                const unsigned told = ::nfs::CodeAt<MeasureFn>(0x0082fb80u)(
                    IndexOf(At<unsigned>(voice, 4)), At<void*>(voice, 0x60),
                    probe, static_cast<unsigned char*>(voice) + 0x6c);
                const unsigned held = At<unsigned>(voice, 8);
                At<unsigned>(voice, 8) =
                    held ^ (((told << 0x14) ^ held) & 0x1f00000u);
                At<unsigned>(voice, 0x6c) -= At<unsigned>(Bank(), 0x10) * 5u;
                return 0;
            }
        } else if (byDistance) {
            if (away >= At<unsigned>(Bank(), 0x10) &&
                away < (At<unsigned>(probe, 4) >> 1)) {
                refused = true;
            }
        }

        if (refused) {
            return -9999;
        }

        if (reach <= 0) {
            settings = (settings & 0xfe1fffffu) | 0x100000u;
            At<unsigned>(voice, 8) = settings;
        }

        const unsigned now = At<unsigned>(voice, 8);
        reach = Level(now);
        At<unsigned>(voice, 0x6c) = 0;

        if (byDistance && At<unsigned>(probe, 4) != 0) {
            if (away < At<unsigned>(Bank(), 0x10)) {
                away += At<unsigned>(probe, 4);
            }
            At<unsigned>(voice, 0x6c) = ::nfs::audio::AudioGroupTimestamp() + away;
            At<unsigned>(voice, 0x6c) -= At<unsigned>(Bank(), 0x10) * 5u;
        }

        bool clip = true;
        if (byBlock) {
            const int block =
                static_cast<int>(((At<unsigned>(sample, 4) >> 0x14) & 0xfu) *
                                 At<unsigned char>(sample, 7));

            // The five bits are read out with their sign, put back one step
            // higher and written back in place, which is a step up in level
            // that saturates on its own.
            const int stretched =
                (static_cast<int>(now & 0xfff00000u) << 7) >> 7;
            const unsigned raised = static_cast<unsigned>(stretched) + 0x100000u;
            At<unsigned>(voice, 8) = now ^ ((raised ^ now) & 0x1f00000u);

            clip = reach >= block;
        }
        if (clip) {
            At<unsigned>(voice, 8) &= 0xfe0fffffu;
        }

        if (byBlock) {
            length /= ((At<unsigned>(sample, 4) >> 0x14) & 0xfu) *
                      At<unsigned char>(sample, 7);
        }
    }

    const int index = IndexOf(At<unsigned>(voice, 4));
    const unsigned told = AudioGroupRegistry::LookupRecordValue(index);

    void* const owner = At<void*>(voice, 0x12c);
    HandleFn* const handle = reinterpret_cast<HandleFn*>(
        At<void*>(*static_cast<void**>(owner), 0x28));
    const int answer = handle(owner, index, told, reach, 0, length);
    At<int>(voice, 0x78) = answer;
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082ff80, nfs::audio::Restart_82ff80);
NFS_DIAGNOSTIC_CODE(0x0082ff80, nfs::audio::Restart_82ff80);
