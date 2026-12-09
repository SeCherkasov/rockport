#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/voices/voice_chain_dispatch.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/streams/time_stretch_stream_handler.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void Insert_824500(void** head, void* node);
}  // namespace nfs::audio



// 0x00822C41, 380 bytes, cdecl over a bare `ret` at 0x00822DBC. Fourteen
// arguments: the farthest incoming slot the body reads is [ebp+0x3C]
// (0x00822D15, 0x00822D83), and the two at [ebp+0x30] and [ebp+0x34] are never
// read -- they exist because the caller pushes them. One caller, 0x00823691.
//
// The first argument picks a 0x5C-byte record out of the table at 0x009C2520
// (0x00822C4F). Six of its words are cleared before anything else, and the
// last thing the body does is put a one in its first byte (0x00822DB6).
//
// Which builder runs is a pair. The second argument gives the kind, through a
// chain of compares rather than a table: 8 is one, 9 is zero, 10 two, 4 three,
// 0x16 four, 0x10 five, 0x17 six, and anything else stays at the -1 that
// `or eax,-1` puts there (0x00822C5E) -- the original does not guard that, and
// neither does this. The third argument gives the variant: one with a positive
// tenth argument is one, zero is two, everything else is zero (0x00822CBC).
// The two combine as variant + kind * 3 (0x00822CD2), and that indexes two
// parallel word tables -- the builders at 0x009C2328 and their block sizes at
// 0x009C2388. A null builder skips the whole first half. Both bases sit
// behind a barrier: left bare, GCC folds each into the start of the data
// run plus a shifted index, an address the original never names.
//
// The block the builder gets is 0x1A bytes of header the body fills itself --
// zero at +0x04, 0xF0 at +0x18, the fourteenth argument's low byte at +0x1A --
// and the parameter block handed alongside it is eleven words of frame at
// [ebp-0x2C], in this order: arguments four, five, seven, eight, nine and ten,
// then the kind's own flag (one for every kind but 9, which gets zero), the
// first argument, the byte at 0x009C218F, the thirteenth argument, and a
// closing zero. That last word is also what goes into record+0x44
// (0x00822D53), and it is a zero on every path.
//
// The sixth argument, when it is there, buys a second block of 0x1834 bytes
// with a header of its own -- 0xC8 rather than 0xF0 at +0x18 -- built by
// 0x008258D1. A non-zero third argument turns the first argument into -1 for
// that call only (0x00822D72).
//
// Both blocks are linked into the list at record+0x40 by 0x00824500.

namespace nfs::audio {
constinit VoiceChainDispatch voiceChainDispatch{};
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The eleven words at [ebp-0x2C], in memory order.
struct Parameters {
    int fourth;
    int fifth;
    int seventh;
    int eighth;
    int ninth;
    int tenth;
    int flag;
    int slot;
    int mode;
    int thirteenth;
    int last;
};

// The builders at 0x009C2328: cdecl, the block first and the parameters
// second.
using BuildFn = void(void* block, Parameters* parameters);
using BuilderPointer = BuildFn*;

BuilderPointer Builder(int entry) {
    using PackedWord = unsigned __attribute__((may_alias));
    // An unrecognized kind indexes the three words preceding the array.
    switch (entry) {
        case -3: return reinterpret_cast<BuilderPointer>(
            *reinterpret_cast<const volatile PackedWord*>(NFS_AT(bss_009C231C)));
        case -2: return reinterpret_cast<BuilderPointer>(Global<const volatile unsigned>(NFS_AT(bss_009C2320)));
        case -1: return reinterpret_cast<BuilderPointer>(Global<const volatile unsigned>(NFS_AT(bss_009C2324)));
    }
    return reinterpret_cast<BuilderPointer>(VoiceChainBuilderSlot(static_cast<unsigned>(entry)));
}

unsigned BlockSize(int entry) {
    auto& dispatch = VoiceChainDispatchState();
    if (entry < 0) return dispatch.sizePrefix[entry + 3];
    if (entry < 14) return dispatch.sizes[entry];
    if (entry == 14) return MixerWorkingSetState().handlerSpan;
    unsigned size;
    const auto* const tail = MixerWorkingSetState().unk_04;
    __builtin_memcpy(&size, tail + (entry - 15) * sizeof(size), sizeof(size));
    return size;
}

// 0x0081E9E7, ours (devicetables.cpp).

// 0x00824500, ours (audio/readbigendian.cpp).
using InsertFn = void(void** head, void* node);


}  // namespace

void BuildVoiceChain_822c41(int slot, int kind, int variantSelector,
                            int fourth, int fifth, int second, int seventh,
                            int eighth, int ninth, int tenth, int /*unused0*/,
                            int /*unused1*/, int thirteenth, int owner) {
    void* const record =
        static_cast<unsigned char*>(Global<void*>(NFS_ADDR(MixerWorkingSetState().recordTable))) + slot * 0x5c;

    ::nfs::StoreWord(record, 0x40, 0);
    ::nfs::StoreWord(record, 0x48, 0);
    At<int>(record, 0x50) = 0;
    At<int>(record, 0x54) = 0;
    At<int>(record, 0x58) = 0;
    ::nfs::StoreWord(record, 0x4c, 0);

    int flag = 1;
    int row = -1;
    if (kind == 0x8) {
        row = 1;
    } else if (kind == 0x9) {
        row = 0;
        flag = 0;
    } else if (kind == 0xa) {
        row = 2;
    } else if (kind == 0x4) {
        row = 3;
    } else if (kind == 0x16) {
        row = 4;
    } else if (kind == 0x10) {
        row = 5;
    } else if (kind == 0x17) {
        row = 6;
    }

    int variant = 0;
    if (variantSelector == 1) {
        if (tenth > 0) {
            variant = 1;
        }
    } else if (variantSelector == 0) {
        variant = 2;
    }

    const int entry = variant + row * 3;
    if (Builder(entry) != nullptr) {
        void* const block = ::nfs::audio::AudioRecordArena::Allocate(BlockSize(entry));
        At<void*>(record, 0x48) = block;

        Parameters parameters;
        parameters.fourth = fourth;
        parameters.fifth = fifth;
        parameters.seventh = seventh;
        parameters.eighth = eighth;
        parameters.ninth = ninth;
        parameters.tenth = tenth;
        parameters.flag = flag;
        parameters.slot = slot;
        parameters.mode =
            static_cast<int>(Global<const unsigned char>(NFS_ADDR(AudioCallbackState().library.deviceFeatureFlags)));
        parameters.thirteenth = thirteenth;
        parameters.last = 0;

        At<int>(At<void*>(record, 0x48), 0x4) = 0;
        At<unsigned short>(At<void*>(record, 0x48), 0x18) = 0xf0;
        At<unsigned char>(At<void*>(record, 0x48), 0x1a) =
            static_cast<unsigned char>(owner);

        void* const currentBlock = At<void*>(record, 0x48);
        // Retail 822D4D reads the slot again after allocation and header writes.
        __asm__ volatile("" : : : "memory");
        Builder(entry)(currentBlock, &parameters);

        At<int>(record, 0x44) = parameters.last;
        ::nfs::Named<InsertFn>(&::nfs::audio::Insert_824500)(
            &At<void*>(record, 0x40), At<void*>(record, 0x48));
    }

    if (second != 0) {
        int carried = slot;
        if (variantSelector != 0) {
            carried = -1;
        }

        void* const block = ::nfs::audio::AudioRecordArena::Allocate(0x1834);
        At<void*>(record, 0x4c) = block;
        At<int>(block, 0x4) = 0;
        At<unsigned short>(At<void*>(record, 0x4c), 0x18) = 0xc8;
        At<unsigned char>(At<void*>(record, 0x4c), 0x1a) =
            static_cast<unsigned char>(owner);

        TimeStretchStreamHandler::Configure(
            static_cast<TimeStretchStreamState*>(At<void*>(record, 0x4c)),
            reinterpret_cast<const unsigned char*>(second), carried);
        ::nfs::Named<InsertFn>(&::nfs::audio::Insert_824500)(
            &At<void*>(record, 0x40), At<void*>(record, 0x4c));
    }

    At<unsigned char>(record, 0x0) = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00822c41, nfs::audio::BuildVoiceChain_822c41);
NFS_DIAGNOSTIC_CODE(0x00822c41, nfs::audio::BuildVoiceChain_822c41);
