#include "game/audio/banks/aems_manager.h"
#include "game/audio/streams/voice_stream_workspace.h"
#include "game/audio/streams/voice_stream_playback.h"
#include "game/audio/streams/voice_stream_configuration.h"
#include "game/audio/streams/ginsu_bank_header.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/vehicle/carsfx_ginsuengine.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
int NFS_THISCALL FindEntry_4af470(const void* self, unsigned first, unsigned second, unsigned third, unsigned fourth);
}  // namespace nfs::audio
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash



// 0x004EDFD0 -- CARSFX_GinsuEngine::StartupGinsu, the bring-up of the one or
// two Ginsu synthesisers a car's engine sound is built out of.
//
// thiscall, bare `ret`, no stack arguments; the one call site is 0x004EE1C0.
//
// It is a loop over the voices, and the loop's bound is written the long way
// round: the count lives at +0xA8 of the settings object at +0x18, and only
// one and two are counts at all. Anything else -- nought included -- takes the
// same exit as running off the end, which stamps the "started" byte at +0x4C
// and returns. The two early returns inside the loop do NOT stamp it, so a
// voice whose bank is missing leaves the engine unstarted.
//
// Each turn is four steps.
//
//   1. The name of the bank. Voice nought takes it from +0x2C of the object at
//      +0xD8 of the settings, voice one from +0x0C of the same object, and
//      either falling null takes the empty string at 0x00890978 -- which the
//      lookup below will not find, so a car without a second bank stops here.
//   2. The lookup. The key is the four words the loader indexes by, built on
//      the stack and handed to 0x004AF470 by value: the 64-bit hash, the
//      32-bit hash and the name itself. The answer is a record of 0x68 bytes;
//      the data the synthesiser wants is behind +0x1C of it when that is set
//      and at +0x20 of it when it is not.
//   3. The memory, out of the audio pool, and only what is not there already:
//      a 0xB0-byte state at +0x00 of the voice record, a workspace at +0x08
//      and a 0x44-byte front end at +0x04 tied to that workspace. The
//      workspace size is 0x9C0 -- 552 samples of four bytes, a four-byte head,
//      and the 0x11C the slot walk at 0x0081DAFD answers with for slot eight.
//      The original computes the 552 with MSVC's ceiling idiom (`fist`,
//      `fisubr`, `sar`, `sub`) over the literal 552.0f at 0x004EE0EA, so
//      there is nothing left for the idiom to round; it is written out as the
//      constant below.
//   4. The parse. 0x004E1280 reads the bank's header, and only if it takes it
//      does the rest happen: the front end is configured, the sample count and
//      the rate are copied out of the state, and the rate is turned into a
//      step -- once, because the field at +0x14 is only filled while it is
//      still negative.
//
// The record of a voice is 0x18 bytes at +0x54 of the engine:
//
//   +0x00  the synthesiser state (0xB0, vtable 0x00898B94)
//   +0x04  the front end (0x44)
//   +0x08  the workspace
//   +0x0C  the sample count, out of +0x08 of the state
//   +0x10  the rate, out of +0x04 of the state
//   +0x14  the step, filled once

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x004AF470, thiscall, `ret 0x10`: nfs::audio::FindEntry_4af470. The key
// travels as four words rather than a structure because that is how the
// restored body takes it.
// 0x004522F0 and 0x004519D0: nfs::hash::Hash64String and nfs::HashString.
using Hash64Fn = unsigned long long(const char* text);
using Hash32Fn = unsigned(const char* text);
// 0x0081DAFD, cdecl: nfs::audio::SlotAt_81dafd. It answers a byte count here,
// not a pointer -- the block it offsets from is nought in this build.
using SlotSizeFn = unsigned(int slot);

// The empty string a missing bank name falls back to.
inline const char* NoName() {
    return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}

// See step 3 of the comment above.
constexpr unsigned kBlockSamples = 552;

}  // namespace

void NFS_THISCALL StartupGinsu(void* self) {
    auto* const ginsuengine = static_cast<CARSFX_GinsuEngine*>(self);
    int voice = 0;

    for (;;) {
        // 0x004EDFF0. One and two are the only counts; everything else ends
        // the loop the same way running off the end does.
        void* const settings = ginsuengine->field_18;
        const int count = At<int>(settings, 0xa8);
        const bool more = (count == 1 && voice < 1) || (count == 2 && voice < 2);
        if (!more) {
            ginsuengine->field_4c = 1;
            return;
        }

        // 0x004EE013. The bank name.
        const char* name = nullptr;
        if (voice == 0) {
            const char* const given =
                At<const char*>(At<void*>(settings, 0xd8), 0x2c);
            name = given != nullptr ? given : NoName();
        } else if (voice == 1) {
            const char* const given =
                At<const char*>(At<void*>(settings, 0xd8), 0x0c);
            name = given != nullptr ? given : NoName();
        }

        // 0x004EE044. The key, four words wide.
        const unsigned long long wide =
            ::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(name);
        const unsigned narrow = ::nfs::Named<Hash32Fn>(&::nfs::HashString)(name);
        const int entry = ::nfs::audio::AemsManager::Global()->FindListing(static_cast<unsigned>(wide), static_cast<unsigned>(wide >> 32), narrow, reinterpret_cast<unsigned>(name));
        if (entry == -1) {
            return;
        }

        const auto& listing = ::nfs::Opaque(SoundLoadListings::Records())[entry];
        void* const linked = listing.asset;
        void* const bank = linked != nullptr
            ? At<void*>(linked, 0x08)
            : reinterpret_cast<void*>(listing.dataWord);
        if (bank == nullptr) {
            return;
        }

        // 0x004EE096. The voice's own record.
        void* const record =
            static_cast<unsigned char*>(self) + voice * 0x18 + 0x54;

        if (At<void*>(record, 0x00) == nullptr) {
            void* const state =
                Alloc(0xb0u, reinterpret_cast<const char*>(NFS_AT(rdata_00899188)), 0u);
            if (state != nullptr) {
                At<unsigned>(state, 0x00) = NFS_AT(rdata_00898B50, 0x44);   // the vtable
                // Read back as a float at the rate line below: one place,
                // two access types.
                ::nfs::StoreWord(state, 0x04, 0u);
                At<unsigned>(state, 0x08) = 0u;
                At<unsigned>(state, 0x0c) = 0u;
                At<unsigned>(state, 0x10) = 0u;
                At<unsigned>(state, 0x14) = 0u;
                At<unsigned>(state, 0x18) = 0u;
            }
            At<void*>(record, 0x00) = state;
        }

        const unsigned head = ::nfs::CodeAt<SlotSizeFn>(0x0081dafdu)(8);
        const unsigned workspaceBytes = head + kBlockSamples * 4u + 4u;

        if (At<void*>(record, 0x08) == nullptr) {
            At<void*>(record, 0x08) = Alloc(
                workspaceBytes, reinterpret_cast<const char*>(NFS_AT(rdata_0089916C)), 0u);
        }

        if (At<void*>(record, 0x04) == nullptr) {
            void* const front =
                Alloc(0x44u, reinterpret_cast<const char*>(NFS_AT(rdata_00899150, 0x4)), 0u);
            if (front != nullptr) {
                VoiceStreamWorkspace::Construct(
                    static_cast<VoiceStreamWorkspace*>(front),
                    reinterpret_cast<unsigned>(At<void*>(record, 0x08)), workspaceBytes);
            }
            At<void*>(record, 0x04) = front;
        }

        // 0x004EE15A. Only a header the state takes carries the rest.
        if (GinsuBankHeader::Parse(
                static_cast<GinsuBankState*>(At<void*>(record, 0x00)), bank) != 0) {
            VoiceStreamConfiguration::Configure(
                static_cast<VoiceStreamWorkspace*>(At<void*>(record, 0x04)),
                At<void*>(record, 0x00));

            void* const state = At<void*>(record, 0x00);
            At<int>(record, 0x0c) = At<int>(state, 0x08);

            // The rate comes out of a four-byte cell, so it is narrow already:
            // the original's `fst` at 0x004EE17F publishes the same bits it
            // stores at +0x10 an instruction later.
            const float rate = At<float>(state, 0x04);
            At<float>(record, 0x10) = rate;

            if (At<int>(record, 0x14) < 0) {
                At<int>(record, 0x14) =
                    VoiceStreamPlayback::Start(
                        static_cast<VoiceStreamWorkspace*>(At<void*>(record, 0x04)), rate);
            }
        }

        ++voice;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004edfd0, nfs::audio::StartupGinsu);
NFS_DIAGNOSTIC_CODE(0x004edfd0, nfs::audio::StartupGinsu);
