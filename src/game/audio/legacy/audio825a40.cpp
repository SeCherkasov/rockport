#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/formats/signed_byte_pcm.h"
#include "game/audio/voices/voice_chain_dispatch.h"
#include "game/audio/streams/sample_buffer_stream_handler.h"
#include "game/audio/streams/buffered_channel_stream_handler.h"
#include "game/audio/streams/word_run_stream_handler.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/vehicle/engine_sound_assignment.h"
#include "game/audio/streams/queued_word_stream_handler.h"
#include "game/audio/streams/looping_word_stream_handler.h"
#include "game/audio/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::memory {
}  // namespace nfs::memory



// Small unassigned_19..21.obj audio-driver bodies (60..99-byte queue).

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00825A40, 61 bytes. Fills one mixer dispatch slot set: the three code
// pointers 0x00827122, 0x0082701D, 0x00826E00 go to 0x009C2340,
// 0x009C2344, 0x009C2348 and the offsets 0x2C, 0x54, 0x3C to 0x009C23A0,
// 0x009C23A4, 0x009C23A8, in the original's store order. Cdecl, bare
// `ret`.
void SetDispatch_825a40() {
    VoiceChainBuilderSlot(6u) = reinterpret_cast<unsigned>(&WordRunStreamHandler::Setup);
    VoiceChainSizeSlot(6u) = 0x2cu;
    VoiceChainSizeSlot(7u) = 0x54u;
    VoiceChainBuilderSlot(7u) = reinterpret_cast<unsigned>(&LoopingWordStreamHandler::Setup);
    VoiceChainBuilderSlot(8u) = reinterpret_cast<unsigned>(&QueuedWordStreamHandler::Setup);
    VoiceChainSizeSlot(8u) = 0x3cu;
}

// 0x00825A7D, 61 bytes. The neighbouring slot set: 0x008273C4,
// 0x008272FF, 0x00827245 to 0x009C2334, 0x009C2338, 0x009C233C and the
// offsets 0x2C, 0x30, 0x34 to 0x009C2394, 0x009C2398, 0x009C239C.
// Cdecl, bare `ret`.
void SetDispatch_825a7d() {
    VoiceChainBuilderSlot(3u) = reinterpret_cast<unsigned>(&SampleBufferStreamHandler::SetupOnce);
    VoiceChainSizeSlot(3u) = 0x2cu;
    VoiceChainBuilderSlot(4u) = reinterpret_cast<unsigned>(&SampleBufferStreamHandler::SetupLooped);
    VoiceChainSizeSlot(4u) = 0x30u;
    VoiceChainBuilderSlot(5u) = reinterpret_cast<unsigned>(&BufferedChannelStreamHandler::Setup);
    VoiceChainSizeSlot(5u) = 0x34u;
}

// 0x008187EC, 62 bytes. Packs an 8x8 block of 16-bit samples (third
// argument, rows of 16 bytes) into signed bytes with saturation
// (`packsswb` against zero) and flips each byte with the 8-byte mask at
// 0x0090BA70, one 8-byte row per output line; the fourth argument is the
// output stride. The first argument is never read. Cdecl, bare `ret`.
void PackRows_8187ec(int unused, unsigned char* out, const short* in,
                     int stride) {
    (void)unused;
    const unsigned char* const mask = ::nfs::Opaque(
        reinterpret_cast<const unsigned char*>(
            &::nfs::video::SimdFilterConstants().sse2ReconstructionSignBias.bytes));
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            int value = in[column];
            if (value < -128) {
                value = -128;
            } else if (value > 127) {
                value = 127;
            }
            out[column] =
                static_cast<unsigned char>(value) ^ mask[column];
        }
        in += 8;
        out += stride;
    }
}

// 0x008199D1, 62 bytes. Current value of a stepped range: the override
// at +0x14 when it lies within [+0x0, +0x4] (signed); otherwise, while
// +0x10 is positive, +0x8 moves by the signed byte at +0xC and wraps --
// past the top it becomes the bottom, below the bottom the top (the
// bottom read before the step) -- and +0x8 is answered. Cdecl, bare
// `ret`.
int Step_8199d1(void* range) {
    const int override = At<int>(range, 0x14);
    const int low = At<int>(range, 0x0);
    if (override >= low && override <= At<int>(range, 0x4)) {
        return override;
    }
    if (At<int>(range, 0x10) > 0) {
        At<int>(range, 0x8) += At<signed char>(range, 0xc);
        const int high = At<int>(range, 0x4);
        const int value = At<int>(range, 0x8);
        if (value > high) {
            At<int>(range, 0x8) = low;
        } else if (value < low) {
            At<int>(range, 0x8) = high;
        }
    }
    return At<int>(range, 0x8);
}

// 0x00825ABA, 66 bytes. Fills the table at 0x009C2550 (0x008273F3, cdecl)
// and installs three handlers with their offsets: 0x008273C4 / 0x2C,
// 0x008272FF / 0x30 and 0x00827245 / 0x34 into 0x009C2328.. and
// 0x009C2388... Cdecl, bare `ret`; the caller 0x00822EF7 does not read eax.

void Install_825aba() {
    SignedBytePcm::BuildTable();
    VoiceChainBuilderSlot(0u) = reinterpret_cast<unsigned>(&SampleBufferStreamHandler::SetupOnce);
    VoiceChainSizeSlot(0u) = 0x2cu;
    VoiceChainBuilderSlot(1u) = reinterpret_cast<unsigned>(&SampleBufferStreamHandler::SetupLooped);
    VoiceChainSizeSlot(1u) = 0x30u;
    VoiceChainBuilderSlot(2u) = reinterpret_cast<unsigned>(&BufferedChannelStreamHandler::Setup);
    VoiceChainSizeSlot(2u) = 0x34u;
}

// 0x004B9030, 67 bytes. Runs 0x004F9020 (cdecl) and then sets byte +0x11
// of every entry in the array at 0x00913E74 (count at 0x00913E7C, both
// re-read on every step) that still has it clear. Cdecl, bare `ret`.
using Mark4b9030Fn = void();

void MarkAll_4b9030() {
    ::nfs::Named<Mark4b9030Fn>(&::nfs::audio::EngineSoundAssignment::Assign)();
    auto& connections = ::nfs::audio::CarSoundConnectionRegistry();
    for (unsigned char** it = reinterpret_cast<unsigned char**>(connections.data);
         it != reinterpret_cast<unsigned char**>(connections.data) +
                   connections.count;
         ++it) {
        unsigned char* const entry = *it;
        if (entry[0x11] == 0u) {
            entry[0x11] = 1u;
        }
    }
}



}  // namespace nfs::audio

NFS_BIND_CODE(0x00825a40, nfs::audio::SetDispatch_825a40);
NFS_DIAGNOSTIC_CODE(0x00825a40, nfs::audio::SetDispatch_825a40);
NFS_BIND_CODE(0x00825a7d, nfs::audio::SetDispatch_825a7d);
NFS_DIAGNOSTIC_CODE(0x00825a7d, nfs::audio::SetDispatch_825a7d);
NFS_BIND_CODE(0x008187ec, nfs::audio::PackRows_8187ec);
NFS_DIAGNOSTIC_CODE(0x008187ec, nfs::audio::PackRows_8187ec);
NFS_BIND_CODE(0x008199d1, nfs::audio::Step_8199d1);
NFS_DIAGNOSTIC_CODE(0x008199d1, nfs::audio::Step_8199d1);
NFS_BIND_CODE(0x00825aba, nfs::audio::Install_825aba);
NFS_DIAGNOSTIC_CODE(0x00825aba, nfs::audio::Install_825aba);
NFS_BIND_CODE(0x004b9030, nfs::audio::MarkAll_4b9030);
NFS_DIAGNOSTIC_CODE(0x004b9030, nfs::audio::MarkAll_4b9030);
