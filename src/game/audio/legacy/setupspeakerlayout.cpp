#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/pan_table_storage.h"
#include "game/audio/voices/voice_channel_adjustments.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// SetUpSpeakerLayout, EA library unit 20.

namespace nfs::audio {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit VoiceChannelAdjustmentStorage voiceChannelAdjustmentStorage{};
#endif

// 0x0081FED2. Lays out the speaker set from the mode byte at 0x009C1FD8 and
// then fills in a fixed block of sixteen-bit angles.
//
// The mode byte is a channel count as the sound layer spells it: 1, 2, 4 or 6.
// Anything else leaves the first block of globals alone entirely -- there is no
// default case, the comparison chain simply runs out.
//
// The first block is a speaker table:
//
//   0x009C1FDC  how many speakers past the first are listed (0, 1, 2 or 3)
//   0x009C1FC4  angle of speaker 0, in degrees
//   0x009C1FC8  angle of speaker 1
//   0x009C1FCC  angle of speaker 2
//   0x009C1FD0  angle of speaker 3
//   0x009C1FD4  angle of speaker 4
//
// Mono (1) and six-channel (6) share the tail of the original that stores 0.0
// into 0x009C1FC4 -- mono reaches it by a jump and six-channel by falling
// through -- so both leave speaker 0 dead ahead. Two channels put the pair at
// 90 and 270 degrees, four put them at the corners, and six is the same four
// corners shifted up one slot with the centre channel in front.
//
// The original writes the angles as raw immediates (0x42B40000 and friends);
// they are exact float values and are written here as the floats they are, so
// that the field is only ever touched as one type.
//
// The second block is a set of sixteen-bit angles -- 0x10000 to the turn, so
// 0xE000 is -45 degrees and 0x2000 is +45. Only the first pair depends on
// anything: the byte at 0x009C205F selects a wider or narrower front pair.
// Three of the words are copied out of 0x009C20A8..0x009C20AC, and the rest are
// constants, three of them zero, which the original spells by writing cx after
// having zeroed ecx at the very top.
//
// cdecl, no arguments, and neither of the two callers looks at eax afterwards.
void SetUpSpeakerLayout_81fed2() {
    const unsigned char channels = *reinterpret_cast<const unsigned char*>(NFS_AT(bss_009C1FD8));

    bool centreAhead = false;
    if (channels == 1) {
        *reinterpret_cast<unsigned*>(NFS_AT(bss_009C1FDC)) = 0u;
        centreAhead = true;
    } else if (channels == 2) {
        *reinterpret_cast<unsigned*>(NFS_AT(bss_009C1FDC)) = 1u;
        PanAngles()[0] = 90.0f;
        PanAngles()[1] = 270.0f;
    } else if (channels == 4) {
        *reinterpret_cast<unsigned*>(NFS_AT(bss_009C1FDC)) = 2u;
        PanAngles()[0] = 45.0f;
        PanAngles()[1] = 135.0f;
        PanAngles()[2] = 225.0f;
        PanAngles()[3] = 315.0f;
    } else if (channels == 6) {
        *reinterpret_cast<unsigned*>(NFS_AT(bss_009C1FDC)) = 3u;
        PanAngles()[1] = 45.0f;
        PanAngles()[2] = 135.0f;
        PanAngles()[3] = 225.0f;
        PanAngles()[4] = 315.0f;
        centreAhead = true;
    }
    if (centreAhead) {
        PanAngles()[0] = 0.0f;
    }

    auto* const stereo = VoiceChannelAdjustments::PublishedRow(2);
    if (*reinterpret_cast<const unsigned char*>(NFS_ADDR(AudioSettingsState().page.format.firstChannels)) == 2) {
        stereo[0] = 0xc000u;
        stereo[1] = 0x4000u;
    } else {
        stereo[0] = 0xe000u;
        stereo[1] = 0x2000u;
    }

    auto* const threeChannels = VoiceChannelAdjustments::PublishedRow(3);
    threeChannels[0] =
        *reinterpret_cast<const unsigned short*>(NFS_ADDR(AudioSettingsState().page.format.speakerAngles[2]));
    threeChannels[1] =
        *reinterpret_cast<const unsigned short*>(NFS_ADDR(AudioSettingsState().page.format.speakerAngles[0]));
    threeChannels[2] =
        *reinterpret_cast<const unsigned short*>(NFS_ADDR(AudioSettingsState().page.format.speakerAngles[1]));

    auto* const fourChannels = VoiceChannelAdjustments::PublishedRow(4);
    fourChannels[0] = 0xe000u;
    fourChannels[1] = 0x2000u;
    fourChannels[2] = 0xa000u;
    fourChannels[3] = 0x6000u;

    auto* const fiveChannels = VoiceChannelAdjustments::PublishedRow(5);
    fiveChannels[0] = 0xe000u;
    fiveChannels[1] = 0x0000u;
    fiveChannels[2] = 0x2000u;
    fiveChannels[3] = 0xa000u;
    fiveChannels[4] = 0x6000u;

    auto* const sixChannels = VoiceChannelAdjustments::PublishedRow(6);
    sixChannels[0] = 0xe000u;
    sixChannels[1] = 0x0000u;
    sixChannels[2] = 0x2000u;
    sixChannels[3] = 0xa000u;
    sixChannels[4] = 0x6000u;
    sixChannels[5] = 0x0000u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081fed2, nfs::audio::SetUpSpeakerLayout_81fed2);
NFS_DIAGNOSTIC_CODE(0x0081fed2, nfs::audio::SetUpSpeakerLayout_81fed2);
