// Zero-filled .data: audio.
//
// The original's zero-filled tail of .data, one definition per object of the `make
// globals` map, at the place the linker gives it: every object is in its
// own subsection `.obss$0x<address>`, which cmake/win32_layout.ld
// concatenates sorted by name, that is by the original's address, each
// aligned to four as the original laid them out. The symbol is the
// object's label: `nfs_data_N` resolves to it (tools/nfsre/datanames.py),
// and `make datasrc` compares the built executable with the original image
// object by object, a pointer by what it points at. `field_XX` has a type
// the original's own reads prove (tools/nfsre/datatypes.py); `unk_XX` is a
// word or byte nothing proves a type for. Only the self-boot executable
// builds this file: the ASI module reads the same bytes inside speed.exe.

#define NFS_COPY_DEFINITIONS
#include "game/audio/original_data/ai_rpm_curve_override.h"
#include "game/audio/original_data/speech_dispatch_slots.h"
#include "game/audio/controllers/frontend_master_volume.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/audio/banks/message_bank_callback_storage.h"
#include "game/audio/capture/sound_capture_session.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/effects/audio_system_storage.h"
#include "game/audio/effects/world_audio_update_gate.h"
#include "game/audio/effects/eax_sound_tables.h"
#include "game/audio/effects/sound_channel_limit_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/mixer/mixmap_publication_storage.h"
#include "game/audio/nis/nis_rev_manager.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/audio/state/audio_clock_state.h"
#include "game/audio/state/engine_sound_registries.h"
#include "game/audio/state/listener_action_keys.h"
#include "game/audio/state/listener_car_vectors.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/voices/stitch_playback_banks.h"

namespace nfs::copy {

NFS_COPY_BSS(0x00992244)
constinit SpeechDispatchInhibit NFS_COPY_NAME(speechDispatchInhibit) = {};
NFS_COPY_ALIAS(bss_00992244, speechDispatchInhibit, 0);

NFS_COPY_BSS(0x0099225C)
constinit NfsPtr NFS_COPY_NAME(publishedSpeechRegistry) = {};
NFS_COPY_ALIAS(bss_0099225C, publishedSpeechRegistry, 0);

}  // namespace nfs::copy

namespace nfs::audio::detail {

struct WorldAudioUpdateGateStorage {
    unsigned gate;
    unsigned reserved[2];
};
static_assert(sizeof(WorldAudioUpdateGateStorage) == 0x0c);
NFS_COPY_BSS(0x00912018)
constinit WorldAudioUpdateGateStorage NFS_COPY_NAME(worldAudioUpdateGateStorage) = {};
NFS_COPY_ALIAS(worldAudioUpdateGate, worldAudioUpdateGateStorage, 0);
NFS_COPY_ALIAS(bss_00912018, worldAudioUpdateGateStorage, 0);

}  // namespace nfs::audio::detail

namespace nfs::audio {

NFS_COPY_BSS(0x00911FA8)
constinit AudioSystemStorage NFS_COPY_NAME(audioSystemStorage){};
NFS_COPY_ALIAS(bss_00911FA8, audioSystemStorage, 0);

NFS_COPY_BSS(0x00912100)
constinit NISRevManagerSlot NFS_COPY_NAME(nisRevManagerSlot){};
NFS_COPY_ALIAS(bss_00912100, nisRevManagerSlot, 0);

NFS_COPY_BSS(0x00992234)
constinit unsigned NFS_COPY_NAME(speechManagerPhase){};
NFS_COPY_ALIAS(bss_00992234, speechManagerPhase, 0);

NFS_COPY_BSS(0x009922C8)
constinit SpeechCache NFS_COPY_NAME(sharedSpeechCache){};
NFS_COPY_ALIAS(bss_009922C8, sharedSpeechCache, 0);

NFS_COPY_BSS(0x009933E0)
constinit SpeechEventList NFS_COPY_NAME(speechEventList){};
NFS_COPY_ALIAS(bss_009933E0, speechEventList, 0);

NFS_COPY_BSS(0x00992718)
constinit Speech_EventHistory NFS_COPY_NAME(speechEventHistory){};
NFS_COPY_ALIAS(bss_00992718, speechEventHistory, 0);

NFS_COPY_BSS(0x009933F0)
constinit attrib::SpeechHashIDMap NFS_COPY_NAME(speechHashIdMap){};
NFS_COPY_ALIAS(bss_009933F0, speechHashIdMap, 0);

NFS_COPY_BSS(0x00993CC8)
constinit SoundAISlot NFS_COPY_NAME(soundAISlot){};
NFS_COPY_ALIAS(bss_00993CC8, soundAISlot, 0);

NFS_COPY_BSS(0x009C1B54)
constinit float NFS_COPY_NAME(audioUpdateRate){};
NFS_COPY_ALIAS(bss_009C1B54, audioUpdateRate, 0);

NFS_COPY_BSS(0x009C21F4)
constinit AudioLibraryVoiceRecord* NFS_COPY_NAME(audioLibraryVoiceTable){};
NFS_COPY_ALIAS(bss_009C21F4, audioLibraryVoiceTable, 0);

NFS_COPY_BSS(0x009C2980)
constinit unsigned NFS_COPY_NAME(audioGroupTimestamp){};
NFS_COPY_ALIAS(bss_009C2980, audioGroupTimestamp, 0);

NFS_COPY_BSS(0x00913DB0)
constinit VehicleSoundRegistry NFS_COPY_NAME(playerCarSoundRegistryStorage){};
NFS_COPY_ALIAS(bss_00913DB0, playerCarSoundRegistryStorage, 0);

NFS_COPY_BSS(0x00913E10)
constinit VehicleSoundRegistry NFS_COPY_NAME(helicopterSoundRegistryStorage){};
NFS_COPY_ALIAS(bss_00913E10, helicopterSoundRegistryStorage, 0);

NFS_COPY_BSS(0x00913E70)
constinit VehicleSoundRegistry NFS_COPY_NAME(carSoundConnectionRegistryStorage){};
NFS_COPY_ALIAS(bss_00913E70, carSoundConnectionRegistryStorage, 0);

NFS_COPY_BSS(0x00914614)
constinit EngineSoundKeyVector NFS_COPY_NAME(pickedSoundKeys){};
NFS_COPY_ALIAS(bss_00914614, pickedSoundKeys, 0);

NFS_COPY_BSS(0x00914660)
constinit EngineSoundPairStorage NFS_COPY_NAME(engineSoundPairStorage){};
NFS_COPY_ALIAS(bss_00914660, engineSoundPairStorage, 0);

NFS_COPY_BSS(0x009147A4)
constinit EngineSoundKeyVector NFS_COPY_NAME(placedSoundKeys){};
NFS_COPY_ALIAS(bss_009147A4, placedSoundKeys, 0);

NFS_COPY_BSS(0x00914958)
constinit EngineSoundPairStorage NFS_COPY_NAME(assignedSoundOwnerStorage){};
NFS_COPY_ALIAS(bss_00914958, assignedSoundOwnerStorage, 0);

NFS_COPY_BSS(0x00914B08)
constinit ProximitySoundSourceStorage NFS_COPY_NAME(proximitySoundSourceStorage){};
NFS_COPY_ALIAS(bss_00914B08, proximitySoundSourceStorage, 0);

// 0x00713950 initializes four lists, each with its own 0x14-byte stride.
NFS_COPY_BSS(0x00993390)
constinit SpeechCodeGroupLists NFS_COPY_NAME(speechCodeGroupLists){};
NFS_COPY_ALIAS(bss_00993390, speechCodeGroupLists, 0);
NFS_COPY_ALIAS(bss_009933A4, speechCodeGroupLists, 0x14);
NFS_COPY_ALIAS(bss_009933A8, speechCodeGroupLists, 0x18);
NFS_COPY_ALIAS(bss_009933BC, speechCodeGroupLists, 0x2c);
NFS_COPY_ALIAS(bss_009933D0, speechCodeGroupLists, 0x40);

namespace playbackdetail {
// 0x004AE1B0 and 0x007C8F50 use the same bank stride and storage.
NFS_COPY_BSS(0x009123E0)
constinit PlaybackBanks NFS_COPY_NAME(stitchPlaybackBanks){};
NFS_COPY_ALIAS(bss_009123E0, stitchPlaybackBanks, 0);
NFS_COPY_ALIAS(bss_009123E4, stitchPlaybackBanks, 4);
NFS_COPY_ALIAS(bss_009123EC, stitchPlaybackBanks, 12);
}  // namespace playbackdetail

NFS_COPY_BSS(0x009C22C8)
constinit SoundCaptureState NFS_COPY_NAME(soundCaptureState) = {};
NFS_COPY_ALIAS(bss_009C22C8, soundCaptureState, 0x00);
NFS_COPY_ALIAS(bss_009C22CC, soundCaptureState, 0x04);
NFS_COPY_ALIAS(bss_009C22D0, soundCaptureState, 0x08);
NFS_COPY_ALIAS(bss_009C22D4, soundCaptureState, 0x0c);
NFS_COPY_ALIAS(bss_009C22D8, soundCaptureState, 0x10);
NFS_COPY_ALIAS(bss_009C22DC, soundCaptureState, 0x14);
NFS_COPY_ALIAS(bss_009C22E0, soundCaptureState, 0x18);
NFS_COPY_ALIAS(bss_009C22E4, soundCaptureState, 0x1c);
NFS_COPY_BSS(0x009145D8)
constinit ListenerActionKeys NFS_COPY_NAME(pendingListenerActionKeys) = {};
NFS_COPY_ALIAS(bss_009145D8, pendingListenerActionKeys, 0x00);
NFS_COPY_ALIAS(bss_009145DC, pendingListenerActionKeys, 0x04);
NFS_COPY_ALIAS(bss_009145E0, pendingListenerActionKeys, 0x08);
NFS_COPY_ALIAS(bss_009145E4, pendingListenerActionKeys, 0x0c);
NFS_COPY_ALIAS(bss_009145E8, pendingListenerActionKeys, 0x10);
NFS_COPY_ALIAS(bss_009145EC, pendingListenerActionKeys, 0x14);
NFS_COPY_ALIAS(bss_009145F0, pendingListenerActionKeys, 0x18);
NFS_COPY_ALIAS(bss_009145F4, pendingListenerActionKeys, 0x1c);

NFS_COPY_BSS(0x00914768)
constinit ListenerActionKeys NFS_COPY_NAME(currentListenerActionKeys) = {};
NFS_COPY_ALIAS(bss_00914768, currentListenerActionKeys, 0x00);
NFS_COPY_ALIAS(bss_0091476C, currentListenerActionKeys, 0x04);
NFS_COPY_ALIAS(bss_00914770, currentListenerActionKeys, 0x08);
NFS_COPY_ALIAS(bss_00914774, currentListenerActionKeys, 0x0c);
NFS_COPY_ALIAS(bss_00914778, currentListenerActionKeys, 0x10);
NFS_COPY_ALIAS(bss_0091477C, currentListenerActionKeys, 0x14);
NFS_COPY_ALIAS(bss_00914780, currentListenerActionKeys, 0x18);
NFS_COPY_ALIAS(bss_00914784, currentListenerActionKeys, 0x1c);

NFS_COPY_BSS(0x009C2BFC)
MessageSpeechCallbacks NFS_COPY_NAME(messageSpeechCallbacks) = {};
NFS_COPY_ALIAS(bss_009C2BFC, messageSpeechCallbacks, 0x0);
NFS_COPY_ALIAS(bss_009C2C08, messageSpeechCallbacks, 0xc);

NFS_COPY_BSS(0x009C2BE0)
MessageDeliveryCallbacks NFS_COPY_NAME(messageDeliveryCallbacks) = {};
NFS_COPY_ALIAS(bss_009C2BE0, messageDeliveryCallbacks, 0x0);
NFS_COPY_ALIAS(bss_009C2BE4, messageDeliveryCallbacks, 0x4);
NFS_COPY_ALIAS(bss_009C2BE8, messageDeliveryCallbacks, 0x8);
NFS_COPY_ALIAS(bss_009C2BEC, messageDeliveryCallbacks, 0xc);
NFS_COPY_ALIAS(bss_009C2BF0, messageDeliveryCallbacks, 0x10);

NFS_COPY_BSS(0x00911F60)
SoundStateManagerSlotArray NFS_COPY_NAME(soundStateManagerSlots) = {};

NFS_COPY_BSS(0x00911EE4)
SoundChannelLimitStorage NFS_COPY_NAME(soundChannelLimitStorage) = {};

NFS_COPY_BSS(0x00914260)
NamedSoundBlockArray NFS_COPY_NAME(namedSoundBlocks) = {};

NFS_COPY_BSS(0x009142A4)
MixMapPublicationStorage NFS_COPY_NAME(mixMapPublicationStorage) = {};

NFS_COPY_BSS(0x00914520)
ListenerCarVectorStorage NFS_COPY_NAME(listenerCarVectorStorage) = {};
}

NFS_COPY_ALIAS(bss_00914520, listenerCarVectorStorage, 0x00);
NFS_COPY_ALIAS(bss_00914524, listenerCarVectorStorage, 0x04);
NFS_COPY_ALIAS(bss_00914528, listenerCarVectorStorage, 0x08);
NFS_COPY_ALIAS(bss_00914540, listenerCarVectorStorage, 0x20);
NFS_COPY_ALIAS(bss_00914544, listenerCarVectorStorage, 0x24);
NFS_COPY_ALIAS(bss_00914548, listenerCarVectorStorage, 0x28);
NFS_COPY_ALIAS(bss_00914560, listenerCarVectorStorage, 0x40);
NFS_COPY_ALIAS(bss_00914580, listenerCarVectorStorage, 0x60);
NFS_COPY_ALIAS(bss_00914584, listenerCarVectorStorage, 0x64);
NFS_COPY_ALIAS(bss_00914588, listenerCarVectorStorage, 0x68);

NFS_COPY_ALIAS(bss_009142A4, mixMapPublicationStorage, 0x00);
NFS_COPY_ALIAS(bss_009142AC, mixMapPublicationStorage, 0x08);
NFS_COPY_ALIAS(bss_009142B4, mixMapPublicationStorage, 0x10);
NFS_COPY_ALIAS(bss_009142BC, mixMapPublicationStorage, 0x18);
NFS_COPY_ALIAS(bss_009142C8, mixMapPublicationStorage, 0x24);
NFS_COPY_ALIAS(bss_009142D0, mixMapPublicationStorage, 0x2c);
NFS_COPY_ALIAS(bss_009142D4, mixMapPublicationStorage, 0x30);
NFS_COPY_ALIAS(bss_009142D8, mixMapPublicationStorage, 0x34);
NFS_COPY_ALIAS(bss_009142DC, mixMapPublicationStorage, 0x38);
NFS_COPY_ALIAS(group_009142E4, mixMapPublicationStorage, 0x40);
NFS_COPY_ALIAS(bss_009142E4, mixMapPublicationStorage, 0x40);
NFS_COPY_ALIAS(bss_009142E5, mixMapPublicationStorage, 0x41);
NFS_COPY_ALIAS(bss_009142E7, mixMapPublicationStorage, 0x43);
NFS_COPY_ALIAS(bss_009142EC, mixMapPublicationStorage, 0x48);
NFS_COPY_ALIAS(bss_009142F0, mixMapPublicationStorage, 0x4c);
NFS_COPY_ALIAS(bss_009142F4, mixMapPublicationStorage, 0x50);
NFS_COPY_ALIAS(bss_00914318, mixMapPublicationStorage, 0x74);
NFS_COPY_ALIAS(bss_00914324, mixMapPublicationStorage, 0x80);
NFS_COPY_ALIAS(bss_00911F60, soundStateManagerSlots, 0x00);
NFS_COPY_ALIAS(bss_00911F64, soundStateManagerSlots, 0x04);
NFS_COPY_ALIAS(bss_00911F68, soundStateManagerSlots, 0x08);
NFS_COPY_ALIAS(bss_00911F6C, soundStateManagerSlots, 0x0c);
NFS_COPY_ALIAS(bss_00911F70, soundStateManagerSlots, 0x10);
NFS_COPY_ALIAS(bss_00911F74, soundStateManagerSlots, 0x14);
NFS_COPY_ALIAS(bss_00911F78, soundStateManagerSlots, 0x18);
NFS_COPY_ALIAS(bss_00911F7C, soundStateManagerSlots, 0x1c);
NFS_COPY_ALIAS(bss_00911F80, soundStateManagerSlots, 0x20);
NFS_COPY_ALIAS(bss_00911F84, soundStateManagerSlots, 0x24);
NFS_COPY_ALIAS(bss_00911F88, soundStateManagerSlots, 0x28);
NFS_COPY_ALIAS(bss_00911F8C, soundStateManagerSlots, 0x2c);
NFS_COPY_ALIAS(bss_00911F90, soundStateManagerSlots, 0x30);

NFS_COPY_ALIAS(bss_00914260, namedSoundBlocks, 0x00);
NFS_COPY_ALIAS(bss_00914264, namedSoundBlocks, 0x04);
NFS_COPY_ALIAS(bss_00914268, namedSoundBlocks, 0x08);
NFS_COPY_ALIAS(bss_0091426C, namedSoundBlocks, 0x0c);
NFS_COPY_ALIAS(bss_00914270, namedSoundBlocks, 0x10);
NFS_COPY_ALIAS(bss_00914274, namedSoundBlocks, 0x14);
NFS_COPY_ALIAS(bss_00914278, namedSoundBlocks, 0x18);
NFS_COPY_ALIAS(bss_0091427C, namedSoundBlocks, 0x1c);
NFS_COPY_ALIAS(bss_00914280, namedSoundBlocks, 0x20);
NFS_COPY_ALIAS(bss_00914284, namedSoundBlocks, 0x24);
NFS_COPY_ALIAS(bss_00914288, namedSoundBlocks, 0x28);
NFS_COPY_ALIAS(bss_0091428C, namedSoundBlocks, 0x2c);

namespace nfs::copy {

NFS_COPY_BSS(0x0091CEF8)
constinit float NFS_COPY_NAME(frontendMasterVolumeInput) = {};
NFS_COPY_ALIAS(bss_0091CEF8, frontendMasterVolumeInput, 0);

NFS_COPY_BSS(0x009C2974)
constinit AudioGroupRegistryFlagStorage NFS_COPY_NAME(group_009C2974) = {};
NFS_COPY_ALIAS(bss_009C2974, group_009C2974, 0);
NFS_COPY_ALIAS(bss_009C2975, group_009C2974, 1);

NFS_COPY_BSS(0x009C29B0)
constinit NfsPtr NFS_COPY_NAME(bss_009C29B0) = {};

NFS_COPY_BSS(0x009923DC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009923DC) = {};

NFS_COPY_BSS(0x009923EC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009923EC) = {};

NFS_COPY_BSS(0x009923F4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009923F4) = {};

NFS_COPY_BSS(0x00992404)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992404) = {};

NFS_COPY_BSS(0x0099240C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099240C) = {};

NFS_COPY_BSS(0x00992414)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992414) = {};

NFS_COPY_BSS(0x00992424)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992424) = {};

NFS_COPY_BSS(0x0099242C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099242C) = {};

NFS_COPY_BSS(0x00992434)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992434) = {};

NFS_COPY_BSS(0x0099243C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099243C) = {};

NFS_COPY_BSS(0x0099244C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099244C) = {};

NFS_COPY_BSS(0x00992454)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992454) = {};

NFS_COPY_BSS(0x0099246C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099246C) = {};

NFS_COPY_BSS(0x00992474)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992474) = {};

NFS_COPY_BSS(0x00992484)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992484) = {};

NFS_COPY_BSS(0x0099248C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099248C) = {};

NFS_COPY_BSS(0x00992494)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992494) = {};

NFS_COPY_BSS(0x0099249C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099249C) = {};

NFS_COPY_BSS(0x009924A4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009924A4) = {};

NFS_COPY_BSS(0x009924AC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009924AC) = {};

NFS_COPY_BSS(0x009924B4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009924B4) = {};

NFS_COPY_BSS(0x009924BC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009924BC) = {};

NFS_COPY_BSS(0x009924D4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009924D4) = {};

NFS_COPY_BSS(0x009924DC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009924DC) = {};

NFS_COPY_BSS(0x009924EC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009924EC) = {};

NFS_COPY_BSS(0x0099251C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099251C) = {};

NFS_COPY_BSS(0x00992534)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992534) = {};

NFS_COPY_BSS(0x0099253C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099253C) = {};

NFS_COPY_BSS(0x00992544)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992544) = {};

NFS_COPY_BSS(0x0099255C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099255C) = {};

NFS_COPY_BSS(0x00992584)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992584) = {};

NFS_COPY_BSS(0x009925AC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925AC) = {};

NFS_COPY_BSS(0x009925B4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925B4) = {};

NFS_COPY_BSS(0x009925BC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925BC) = {};

NFS_COPY_BSS(0x009925C4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925C4) = {};

NFS_COPY_BSS(0x009925D4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925D4) = {};

NFS_COPY_BSS(0x009925DC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925DC) = {};

NFS_COPY_BSS(0x009925E4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925E4) = {};

NFS_COPY_BSS(0x009925EC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925EC) = {};

NFS_COPY_BSS(0x009925FC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009925FC) = {};

NFS_COPY_BSS(0x00992604)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992604) = {};

NFS_COPY_BSS(0x0099260C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099260C) = {};

NFS_COPY_BSS(0x00992614)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992614) = {};

NFS_COPY_BSS(0x00992634)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992634) = {};

NFS_COPY_BSS(0x00992654)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992654) = {};

NFS_COPY_BSS(0x00992664)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992664) = {};

NFS_COPY_BSS(0x00992678)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992678) = {};

NFS_COPY_BSS(0x00992688)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992688) = {};

NFS_COPY_BSS(0x00992698)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992698) = {};

NFS_COPY_BSS(0x009926A8)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009926A8) = {};

NFS_COPY_BSS(0x009926C0)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009926C0) = {};

NFS_COPY_BSS(0x009926CC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009926CC) = {};

NFS_COPY_BSS(0x009926D8)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009926D8) = {};

NFS_COPY_BSS(0x009926E0)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009926E0) = {};

NFS_COPY_BSS(0x00992708)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992708) = {};

NFS_COPY_BSS(0x00993C58)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993C58) = {};

NFS_COPY_BSS(0x00993C70)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993C70) = {};

NFS_COPY_BSS(0x00993C80)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993C80) = {};

NFS_COPY_BSS(0x00993C88)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993C88) = {};

NFS_COPY_BSS(0x00993C98)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993C98) = {};

NFS_COPY_BSS(0x00993CA0)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993CA0) = {};

NFS_COPY_BSS(0x00993CB0)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993CB0) = {};

NFS_COPY_BSS(0x00993CB8)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00993CB8) = {};

// Pursuit speech registration at 0x006FD6B0 uses independent CSIS handles.
NFS_COPY_BSS(0x00992314)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992314) = {};

NFS_COPY_BSS(0x0099231C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099231C) = {};

NFS_COPY_BSS(0x0099232C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099232C) = {};

NFS_COPY_BSS(0x00992334)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992334) = {};

NFS_COPY_BSS(0x0099234C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099234C) = {};

NFS_COPY_BSS(0x00992354)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992354) = {};

NFS_COPY_BSS(0x0099235C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099235C) = {};

NFS_COPY_BSS(0x0099236C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099236C) = {};

NFS_COPY_BSS(0x0099237C)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_0099237C) = {};

NFS_COPY_BSS(0x00992384)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992384) = {};

NFS_COPY_BSS(0x00992394)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_00992394) = {};

NFS_COPY_BSS(0x009923A4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009923A4) = {};

NFS_COPY_BSS(0x009923BC)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009923BC) = {};

NFS_COPY_BSS(0x009923C4)
constinit audio::CsisFunctionHandle NFS_COPY_NAME(bss_009923C4) = {};

NFS_COPY_BSS(0x00911768)
AudioStartupClearWords NFS_COPY_NAME(audioStartupClearWords) = {};
NFS_COPY_ALIAS(bss_00911768, audioStartupClearWords, 0x0);
NFS_COPY_ALIAS(bss_0091176C, audioStartupClearWords, 0x4);
NFS_COPY_ALIAS(bss_00911770, audioStartupClearWords, 0x8);
NFS_COPY_ALIAS(bss_00911774, audioStartupClearWords, 0xC);
NFS_COPY_ALIAS(bss_00911778, audioStartupClearWords, 0x10);
NFS_COPY_ALIAS(bss_0091177C, audioStartupClearWords, 0x14);
NFS_COPY_ALIAS(bss_00911780, audioStartupClearWords, 0x18);
NFS_COPY_ALIAS(bss_00911784, audioStartupClearWords, 0x1C);
NFS_COPY_ALIAS(bss_00911788, audioStartupClearWords, 0x20);
NFS_COPY_ALIAS(bss_0091178C, audioStartupClearWords, 0x24);
NFS_COPY_ALIAS(bss_00911790, audioStartupClearWords, 0x28);
NFS_COPY_ALIAS(bss_00911794, audioStartupClearWords, 0x2C);
NFS_COPY_ALIAS(bss_00911798, audioStartupClearWords, 0x30);
NFS_COPY_ALIAS(bss_0091179C, audioStartupClearWords, 0x34);
NFS_COPY_ALIAS(bss_009117A0, audioStartupClearWords, 0x38);
NFS_COPY_ALIAS(bss_009117A4, audioStartupClearWords, 0x3C);
NFS_COPY_ALIAS(bss_009117A8, audioStartupClearWords, 0x40);
NFS_COPY_ALIAS(bss_009117AC, audioStartupClearWords, 0x44);
NFS_COPY_ALIAS(bss_009117B0, audioStartupClearWords, 0x48);
NFS_COPY_ALIAS(bss_009117B4, audioStartupClearWords, 0x4C);
NFS_COPY_ALIAS(bss_009117B8, audioStartupClearWords, 0x50);
NFS_COPY_ALIAS(bss_009117BC, audioStartupClearWords, 0x54);
NFS_COPY_ALIAS(bss_009117C0, audioStartupClearWords, 0x58);
NFS_COPY_ALIAS(bss_009117C4, audioStartupClearWords, 0x5C);
NFS_COPY_ALIAS(bss_009117C8, audioStartupClearWords, 0x60);
NFS_COPY_ALIAS(bss_009117CC, audioStartupClearWords, 0x64);

NFS_COPY_BSS(0x009117E4)
NfsPtr NFS_COPY_NAME(bss_009117E4) = {};

NFS_COPY_BSS(0x00911E98)
Bss_00911E98 NFS_COPY_NAME(bss_00911E98) = {};

NFS_COPY_BSS(0x00911E9C)
Bss_00911E9C NFS_COPY_NAME(bss_00911E9C) = {};

NFS_COPY_BSS(0x00911EBC)
NfsPtr NFS_COPY_NAME(bss_00911EBC) = {};

NFS_COPY_BSS(0x00911EC0)
Bss_00911EC0 NFS_COPY_NAME(bss_00911EC0) = {};

NFS_COPY_BSS(0x00911ED4)
Bss_00911ED4 NFS_COPY_NAME(bss_00911ED4) = {};

NFS_COPY_ALIAS(bss_00911EE4, soundChannelLimitStorage, 0x00);
NFS_COPY_ALIAS(bss_00911EF0, soundChannelLimitStorage, 0x0c);
NFS_COPY_ALIAS(bss_00911EF4, soundChannelLimitStorage, 0x10);
NFS_COPY_ALIAS(bss_00911EF8, soundChannelLimitStorage, 0x14);
NFS_COPY_ALIAS(bss_00911EFC, soundChannelLimitStorage, 0x18);
NFS_COPY_ALIAS(bss_00911F00, soundChannelLimitStorage, 0x1c);
NFS_COPY_ALIAS(bss_00911F10, soundChannelLimitStorage, 0x2c);
NFS_COPY_ALIAS(bss_00911F18, soundChannelLimitStorage, 0x34);

NFS_COPY_BSS(0x00911F54)
uint32_t NFS_COPY_NAME(bss_00911F54) = {};

NFS_COPY_BSS(0x00911F58)
NfsPtr NFS_COPY_NAME(bss_00911F58) = {};

NFS_COPY_BSS(0x00911F5C)
uint32_t NFS_COPY_NAME(bss_00911F5C) = {};

NFS_COPY_BSS(0x00911F94)
Bss_00911F94 NFS_COPY_NAME(bss_00911F94) = {};

NFS_COPY_BSS(0x00911F9C)
Bss_00911F9C NFS_COPY_NAME(bss_00911F9C) = {};

NFS_COPY_BSS(0x00911FA0)
uint32_t NFS_COPY_NAME(bss_00911FA0) = {};

NFS_COPY_BSS(0x00911FA4)
uint32_t NFS_COPY_NAME(bss_00911FA4) = {};

NFS_COPY_BSS(0x00911FBC)
Bss_00911FBC NFS_COPY_NAME(bss_00911FBC) = {};

NFS_COPY_BSS(0x00911FC8)
uint32_t NFS_COPY_NAME(bss_00911FC8) = {};

NFS_COPY_BSS(0x00911FCC)
Bss_00911FCC NFS_COPY_NAME(bss_00911FCC) = {};

NFS_COPY_BSS(0x00911FE0)
uint32_t NFS_COPY_NAME(bss_00911FE0) = {};

NFS_COPY_BSS(0x00911FE4)
Group_00911FE4 NFS_COPY_NAME(group_00911FE4) = {};
NFS_COPY_ALIAS(bss_00911FE4, group_00911FE4, 0);
NFS_COPY_ALIAS(bss_00911FE5, group_00911FE4, 1);

NFS_COPY_BSS(0x00911FF8)
Group_00911FF8 NFS_COPY_NAME(group_00911FF8) = {};
NFS_COPY_ALIAS(bss_00911FF8, group_00911FF8, 0);
NFS_COPY_ALIAS(bss_00911FF9, group_00911FF8, 1);
NFS_COPY_ALIAS(bss_00911FFA, group_00911FF8, 2);

NFS_COPY_BSS(0x0091205C)
Bss_0091205C NFS_COPY_NAME(bss_0091205C) = {};

NFS_COPY_BSS(0x0091206C)
Bss_0091206C NFS_COPY_NAME(bss_0091206C) = {};

NFS_COPY_BSS(0x00912078)
uint32_t NFS_COPY_NAME(bss_00912078) = {};

NFS_COPY_BSS(0x0091207C)
Bss_0091207C NFS_COPY_NAME(bss_0091207C) = {};

NFS_COPY_BSS(0x00912088)
uint32_t NFS_COPY_NAME(bss_00912088) = {};

NFS_COPY_BSS(0x0091208C)
Bss_0091208C NFS_COPY_NAME(bss_0091208C) = {};

NFS_COPY_BSS(0x009120B4)
Bss_009120B4 NFS_COPY_NAME(bss_009120B4) = {};

NFS_COPY_BSS(0x009120C4)
NfsPtr NFS_COPY_NAME(bss_009120C4) = {};

NFS_COPY_BSS(0x009120C8)
Bss_009120C8 NFS_COPY_NAME(bss_009120C8) = {};

NFS_COPY_BSS(0x009120D0)
Bss_009120D0 NFS_COPY_NAME(bss_009120D0) = {};

NFS_COPY_BSS(0x009120D8)
Bss_009120D8 NFS_COPY_NAME(bss_009120D8) = {};

NFS_COPY_BSS(0x009120DC)
uint32_t NFS_COPY_NAME(bss_009120DC) = {};

NFS_COPY_BSS(0x009120E0)
uint32_t NFS_COPY_NAME(bss_009120E0) = {};

NFS_COPY_BSS(0x009120E4)
NfsPtr NFS_COPY_NAME(bss_009120E4) = {};

NFS_COPY_BSS(0x009120E8)
uint32_t NFS_COPY_NAME(bss_009120E8) = {};

NFS_COPY_BSS(0x009120EC)
Bss_009120EC NFS_COPY_NAME(bss_009120EC) = {};

NFS_COPY_BSS(0x00912120)
Bss_00912120 NFS_COPY_NAME(bss_00912120) = {};

NFS_COPY_BSS(0x00912128)
uint32_t NFS_COPY_NAME(bss_00912128) = {};

NFS_COPY_BSS(0x0091212C)
uint32_t NFS_COPY_NAME(bss_0091212C) = {};

NFS_COPY_BSS(0x00912130)
NfsPtr NFS_COPY_NAME(bss_00912130) = {};

NFS_COPY_BSS(0x00912134)
NfsPtr NFS_COPY_NAME(bss_00912134) = {};

NFS_COPY_BSS(0x00912138)
Bss_00912138 NFS_COPY_NAME(bss_00912138) = {};

NFS_COPY_BSS(0x009121CC)
Bss_009121CC NFS_COPY_NAME(bss_009121CC) = {};

NFS_COPY_BSS(0x00912270)
Bss_00912270 NFS_COPY_NAME(bss_00912270) = {};

NFS_COPY_BSS(0x00912398)
Bss_00912398 NFS_COPY_NAME(bss_00912398) = {};

NFS_COPY_BSS(0x00912828)
Bss_00912828 NFS_COPY_NAME(bss_00912828) = {};

NFS_COPY_BSS(0x00913C40)
float NFS_COPY_NAME(bss_00913C40) = {};

NFS_COPY_BSS(0x00913C44)
uint32_t NFS_COPY_NAME(bss_00913C44) = {};

NFS_COPY_BSS(0x00914290)
NfsPtr NFS_COPY_NAME(bss_00914290) = {};

NFS_COPY_BSS(0x00914294)
NfsPtr NFS_COPY_NAME(bss_00914294) = {};

NFS_COPY_BSS(0x00914298)
uint32_t NFS_COPY_NAME(bss_00914298) = {};

NFS_COPY_BSS(0x0091429C)
uint32_t NFS_COPY_NAME(bss_0091429C) = {};

NFS_COPY_BSS(0x009142A0)
NfsPtr NFS_COPY_NAME(bss_009142A0) = {};

NFS_COPY_BSS(0x0091432C)
NfsPtr NFS_COPY_NAME(bss_0091432C) = {};

NFS_COPY_BSS(0x00914330)
Bss_00914330 NFS_COPY_NAME(bss_00914330) = {};

NFS_COPY_BSS(0x00914354)
Bss_00914354 NFS_COPY_NAME(bss_00914354) = {};

NFS_COPY_BSS(0x00914358)
float NFS_COPY_NAME(bss_00914358) = {};

NFS_COPY_BSS(0x0091435C)
NfsPtr NFS_COPY_NAME(bss_0091435C) = {};

NFS_COPY_BSS(0x00914360)
Bss_00914360 NFS_COPY_NAME(bss_00914360) = {};

NFS_COPY_BSS(0x0091436C)
Bss_0091436C NFS_COPY_NAME(bss_0091436C) = {};

NFS_COPY_BSS(0x009143FC)
uint32_t NFS_COPY_NAME(bss_009143FC) = {};

// Keep the opaque fallback bytes in the copied run: the mixer stores their
// address in its graph, separately from the callback pointer registrations.
NFS_COPY_BSS(0x00914414)
Bss_00914414 NFS_COPY_NAME(bss_00914414) = {};

NFS_COPY_BSS(0x0091441C)
uint32_t NFS_COPY_NAME(bss_0091441C) = {};

NFS_COPY_BSS(0x00914420)
uint32_t NFS_COPY_NAME(bss_00914420) = {};

NFS_COPY_BSS(0x00914424)
Bss_00914424 NFS_COPY_NAME(bss_00914424) = {};

NFS_COPY_BSS(0x009145B0)
Bss_009145B0 NFS_COPY_NAME(bss_009145B0) = {};

NFS_COPY_BSS(0x0091474C)
Bss_0091474C NFS_COPY_NAME(bss_0091474C) = {};

NFS_COPY_BSS(0x009147D4)
Bss_009147D4 NFS_COPY_NAME(bss_009147D4) = {};

NFS_COPY_BSS(0x009147DC)
Bss_009147DC NFS_COPY_NAME(bss_009147DC) = {};

NFS_COPY_BSS(0x009147E4)
Bss_009147E4 NFS_COPY_NAME(bss_009147E4) = {};

NFS_COPY_BSS(0x009147EC)
Bss_009147EC NFS_COPY_NAME(bss_009147EC) = {};

NFS_COPY_BSS(0x009147F4)
Bss_009147F4 NFS_COPY_NAME(bss_009147F4) = {};

NFS_COPY_BSS(0x009147FC)
Bss_009147FC NFS_COPY_NAME(bss_009147FC) = {};

NFS_COPY_BSS(0x00914804)
Bss_00914804 NFS_COPY_NAME(bss_00914804) = {};

NFS_COPY_BSS(0x0091480C)
Bss_0091480C NFS_COPY_NAME(bss_0091480C) = {};

NFS_COPY_BSS(0x00914814)
Bss_00914814 NFS_COPY_NAME(bss_00914814) = {};

NFS_COPY_BSS(0x0091481C)
Bss_0091481C NFS_COPY_NAME(bss_0091481C) = {};

NFS_COPY_BSS(0x00914824)
Bss_00914824 NFS_COPY_NAME(bss_00914824) = {};

NFS_COPY_BSS(0x0091482C)
Bss_0091482C NFS_COPY_NAME(bss_0091482C) = {};

NFS_COPY_BSS(0x00914834)
Bss_00914834 NFS_COPY_NAME(bss_00914834) = {};

NFS_COPY_BSS(0x0091483C)
Bss_0091483C NFS_COPY_NAME(bss_0091483C) = {};

NFS_COPY_BSS(0x00914844)
Bss_00914844 NFS_COPY_NAME(bss_00914844) = {};

NFS_COPY_BSS(0x0091484C)
Bss_0091484C NFS_COPY_NAME(bss_0091484C) = {};

NFS_COPY_BSS(0x00914854)
Bss_00914854 NFS_COPY_NAME(bss_00914854) = {};

NFS_COPY_BSS(0x0091485C)
Bss_0091485C NFS_COPY_NAME(bss_0091485C) = {};

NFS_COPY_BSS(0x00914864)
Bss_00914864 NFS_COPY_NAME(bss_00914864) = {};

NFS_COPY_BSS(0x0091486C)
Bss_0091486C NFS_COPY_NAME(bss_0091486C) = {};

NFS_COPY_BSS(0x00914874)
Bss_00914874 NFS_COPY_NAME(bss_00914874) = {};

NFS_COPY_BSS(0x0091487C)
Bss_0091487C NFS_COPY_NAME(bss_0091487C) = {};

NFS_COPY_BSS(0x00914884)
Bss_00914884 NFS_COPY_NAME(bss_00914884) = {};

NFS_COPY_BSS(0x0091488C)
Bss_0091488C NFS_COPY_NAME(bss_0091488C) = {};

NFS_COPY_BSS(0x00914894)
Bss_00914894 NFS_COPY_NAME(bss_00914894) = {};

NFS_COPY_BSS(0x0091489C)
Bss_0091489C NFS_COPY_NAME(bss_0091489C) = {};

NFS_COPY_BSS(0x009148A4)
Bss_009148A4 NFS_COPY_NAME(bss_009148A4) = {};

NFS_COPY_BSS(0x009148AC)
Bss_009148AC NFS_COPY_NAME(bss_009148AC) = {};

NFS_COPY_BSS(0x009148B4)
Bss_009148B4 NFS_COPY_NAME(bss_009148B4) = {};

NFS_COPY_BSS(0x009148BC)
Bss_009148BC NFS_COPY_NAME(bss_009148BC) = {};

NFS_COPY_BSS(0x009148C4)
Bss_009148C4 NFS_COPY_NAME(bss_009148C4) = {};

NFS_COPY_BSS(0x009148CC)
Bss_009148CC NFS_COPY_NAME(bss_009148CC) = {};

NFS_COPY_BSS(0x009148D4)
Bss_009148D4 NFS_COPY_NAME(bss_009148D4) = {};

NFS_COPY_BSS(0x009148F8)
Bss_009148F8 NFS_COPY_NAME(bss_009148F8) = {};

NFS_COPY_BSS(0x0091491C)
Bss_0091491C NFS_COPY_NAME(bss_0091491C) = {};

NFS_COPY_BSS(0x00914924)
Bss_00914924 NFS_COPY_NAME(bss_00914924) = {};

NFS_COPY_BSS(0x00914934)
Bss_00914934 NFS_COPY_NAME(bss_00914934) = {};

NFS_COPY_BSS(0x0091493C)
Bss_0091493C NFS_COPY_NAME(bss_0091493C) = {};

NFS_COPY_BSS(0x00914944)
Bss_00914944 NFS_COPY_NAME(bss_00914944) = {};

NFS_COPY_BSS(0x0091494C)
Bss_0091494C NFS_COPY_NAME(bss_0091494C) = {};

NFS_COPY_BSS(0x00914A28)
Bss_00914A28 NFS_COPY_NAME(bss_00914A28) = {};

NFS_COPY_BSS(0x00914A30)
Bss_00914A30 NFS_COPY_NAME(bss_00914A30) = {};

NFS_COPY_BSS(0x00914A4C)
Bss_00914A4C NFS_COPY_NAME(bss_00914A4C) = {};

NFS_COPY_BSS(0x00914A54)
Bss_00914A54 NFS_COPY_NAME(bss_00914A54) = {};

NFS_COPY_BSS(0x00914A7C)
Bss_00914A7C NFS_COPY_NAME(bss_00914A7C) = {};

NFS_COPY_BSS(0x00914A84)
Bss_00914A84 NFS_COPY_NAME(bss_00914A84) = {};

NFS_COPY_BSS(0x00914AB4)
uint32_t NFS_COPY_NAME(bss_00914AB4) = {};

NFS_COPY_BSS(0x00914AB8)
Bss_00914AB8 NFS_COPY_NAME(bss_00914AB8) = {};

NFS_COPY_BSS(0x00914ABC)
uint32_t NFS_COPY_NAME(bss_00914ABC) = {};

NFS_COPY_BSS(0x00914AC0)
uint32_t NFS_COPY_NAME(bss_00914AC0) = {};

NFS_COPY_BSS(0x00914AC4)
uint32_t NFS_COPY_NAME(bss_00914AC4) = {};

NFS_COPY_BSS(0x00914AC8)
uint32_t NFS_COPY_NAME(bss_00914AC8) = {};

NFS_COPY_BSS(0x00914ACC)
uint32_t NFS_COPY_NAME(bss_00914ACC) = {};

NFS_COPY_BSS(0x00914AD0)
uint32_t NFS_COPY_NAME(bss_00914AD0) = {};

NFS_COPY_BSS(0x00914AD4)
uint32_t NFS_COPY_NAME(bss_00914AD4) = {};

NFS_COPY_BSS(0x00914AD8)
uint32_t NFS_COPY_NAME(bss_00914AD8) = {};

NFS_COPY_BSS(0x00914ADC)
uint32_t NFS_COPY_NAME(bss_00914ADC) = {};

NFS_COPY_BSS(0x00914AE0)
uint32_t NFS_COPY_NAME(bss_00914AE0) = {};

NFS_COPY_BSS(0x00914AE4)
uint32_t NFS_COPY_NAME(bss_00914AE4) = {};

NFS_COPY_BSS(0x00914AE8)
Bss_00914AE8 NFS_COPY_NAME(bss_00914AE8) = {};

NFS_COPY_BSS(0x00914AF4)
uint32_t NFS_COPY_NAME(bss_00914AF4) = {};

NFS_COPY_BSS(0x00914AF8)
float NFS_COPY_NAME(bss_00914AF8) = {};

NFS_COPY_BSS(0x00914AFC)
uint32_t NFS_COPY_NAME(bss_00914AFC) = {};

NFS_COPY_BSS(0x00914B00)
uint32_t NFS_COPY_NAME(bss_00914B00) = {};

NFS_COPY_BSS(0x00914B04)
uint32_t NFS_COPY_NAME(bss_00914B04) = {};

NFS_COPY_BSS(0x009260A8)
Group_009260A8 NFS_COPY_NAME(group_009260A8) = {};
NFS_COPY_ALIAS(bss_009260A8, group_009260A8, 0);
NFS_COPY_ALIAS(bss_009260B2, group_009260A8, 10);

NFS_COPY_BSS(0x0099221C)
Bss_0099221C NFS_COPY_NAME(bss_0099221C) = {};

NFS_COPY_BSS(0x00992224)
Bss_00992224 NFS_COPY_NAME(bss_00992224) = {};

NFS_COPY_BSS(0x00992238)
uint32_t NFS_COPY_NAME(bss_00992238) = {};

NFS_COPY_BSS(0x0099223C)
Bss_0099223C NFS_COPY_NAME(bss_0099223C) = {};

NFS_COPY_BSS(0x00992240)
NfsPtr NFS_COPY_NAME(bss_00992240) = {};

NFS_COPY_BSS(0x00992248)
uint32_t NFS_COPY_NAME(bss_00992248) = {};

NFS_COPY_BSS(0x0099224C)
uint32_t NFS_COPY_NAME(bss_0099224C) = {};

NFS_COPY_BSS(0x00992250)
float NFS_COPY_NAME(bss_00992250) = {};

NFS_COPY_BSS(0x00992254)
uint32_t NFS_COPY_NAME(bss_00992254) = {};

NFS_COPY_BSS(0x00992258)
float NFS_COPY_NAME(bss_00992258) = {};

NFS_COPY_BSS(0x00992260)
Bss_00992260 NFS_COPY_NAME(bss_00992260) = {};

NFS_COPY_BSS(0x00992264)
Bss_00992264 NFS_COPY_NAME(bss_00992264) = {};

NFS_COPY_BSS(0x0099226C)
NfsPtr NFS_COPY_NAME(bss_0099226C) = {};

NFS_COPY_BSS(0x00992270)
NfsPtr NFS_COPY_NAME(bss_00992270) = {};

NFS_COPY_BSS(0x00992274)
NfsPtr NFS_COPY_NAME(bss_00992274) = {};

NFS_COPY_BSS(0x00992278)
uint32_t NFS_COPY_NAME(bss_00992278) = {};

NFS_COPY_BSS(0x0099227C)
NfsPtr NFS_COPY_NAME(bss_0099227C) = {};

NFS_COPY_BSS(0x00992280)
NfsPtr NFS_COPY_NAME(bss_00992280) = {};

NFS_COPY_BSS(0x00992284)
NfsPtr NFS_COPY_NAME(bss_00992284) = {};

NFS_COPY_BSS(0x00992288)
NfsPtr NFS_COPY_NAME(bss_00992288) = {};

NFS_COPY_BSS(0x0099228C)
uint32_t NFS_COPY_NAME(bss_0099228C) = {};

NFS_COPY_BSS(0x00992290)
NfsPtr NFS_COPY_NAME(bss_00992290) = {};

NFS_COPY_BSS(0x009922A0)
uint32_t NFS_COPY_NAME(bss_009922A0) = {};

NFS_COPY_BSS(0x009922A4)
uint32_t NFS_COPY_NAME(bss_009922A4) = {};

NFS_COPY_BSS(0x009922A8)
uint32_t NFS_COPY_NAME(bss_009922A8) = {};

NFS_COPY_BSS(0x009922AC)
Bss_009922AC NFS_COPY_NAME(bss_009922AC) = {};

NFS_COPY_BSS(0x009922B4)
Bss_009922B4 NFS_COPY_NAME(bss_009922B4) = {};

NFS_COPY_BSS(0x009922BC)
uint32_t NFS_COPY_NAME(bss_009922BC) = {};

NFS_COPY_BSS(0x009922C0)
uint32_t NFS_COPY_NAME(bss_009922C0) = {};

NFS_COPY_BSS(0x009922C4)
float NFS_COPY_NAME(bss_009922C4) = {};

NFS_COPY_BSS(0x0099230C)
Bss_0099230C NFS_COPY_NAME(bss_0099230C) = {};

NFS_COPY_BSS(0x00992324)
Bss_00992324 NFS_COPY_NAME(bss_00992324) = {};

NFS_COPY_BSS(0x0099233C)
Bss_0099233C NFS_COPY_NAME(bss_0099233C) = {};

NFS_COPY_BSS(0x00992344)
Bss_00992344 NFS_COPY_NAME(bss_00992344) = {};

NFS_COPY_BSS(0x00992364)
Bss_00992364 NFS_COPY_NAME(bss_00992364) = {};

NFS_COPY_BSS(0x00992374)
Bss_00992374 NFS_COPY_NAME(bss_00992374) = {};

NFS_COPY_BSS(0x0099238C)
Bss_0099238C NFS_COPY_NAME(bss_0099238C) = {};

NFS_COPY_BSS(0x0099239C)
Bss_0099239C NFS_COPY_NAME(bss_0099239C) = {};

NFS_COPY_BSS(0x009923AC)
Bss_009923AC NFS_COPY_NAME(bss_009923AC) = {};

NFS_COPY_BSS(0x009923B4)
Bss_009923B4 NFS_COPY_NAME(bss_009923B4) = {};

NFS_COPY_BSS(0x009923CC)
Bss_009923CC NFS_COPY_NAME(bss_009923CC) = {};

NFS_COPY_BSS(0x009923D4)
Bss_009923D4 NFS_COPY_NAME(bss_009923D4) = {};

NFS_COPY_BSS(0x009923E4)
Bss_009923E4 NFS_COPY_NAME(bss_009923E4) = {};

NFS_COPY_BSS(0x009923FC)
Bss_009923FC NFS_COPY_NAME(bss_009923FC) = {};

NFS_COPY_BSS(0x0099241C)
Bss_0099241C NFS_COPY_NAME(bss_0099241C) = {};

NFS_COPY_BSS(0x00992444)
Bss_00992444 NFS_COPY_NAME(bss_00992444) = {};

NFS_COPY_BSS(0x0099245C)
Bss_0099245C NFS_COPY_NAME(bss_0099245C) = {};

NFS_COPY_BSS(0x00992464)
Bss_00992464 NFS_COPY_NAME(bss_00992464) = {};

NFS_COPY_BSS(0x0099247C)
Bss_0099247C NFS_COPY_NAME(bss_0099247C) = {};

NFS_COPY_BSS(0x009924C4)
Bss_009924C4 NFS_COPY_NAME(bss_009924C4) = {};

NFS_COPY_BSS(0x009924CC)
Bss_009924CC NFS_COPY_NAME(bss_009924CC) = {};

NFS_COPY_BSS(0x009924E4)
Bss_009924E4 NFS_COPY_NAME(bss_009924E4) = {};

NFS_COPY_BSS(0x009924F4)
Bss_009924F4 NFS_COPY_NAME(bss_009924F4) = {};

NFS_COPY_BSS(0x009924FC)
Bss_009924FC NFS_COPY_NAME(bss_009924FC) = {};

NFS_COPY_BSS(0x00992504)
Bss_00992504 NFS_COPY_NAME(bss_00992504) = {};

NFS_COPY_BSS(0x0099250C)
Bss_0099250C NFS_COPY_NAME(bss_0099250C) = {};

NFS_COPY_BSS(0x00992514)
Bss_00992514 NFS_COPY_NAME(bss_00992514) = {};

NFS_COPY_BSS(0x00992524)
Bss_00992524 NFS_COPY_NAME(bss_00992524) = {};

NFS_COPY_BSS(0x0099252C)
Bss_0099252C NFS_COPY_NAME(bss_0099252C) = {};

NFS_COPY_BSS(0x0099254C)
Bss_0099254C NFS_COPY_NAME(bss_0099254C) = {};

NFS_COPY_BSS(0x00992554)
Bss_00992554 NFS_COPY_NAME(bss_00992554) = {};

NFS_COPY_BSS(0x00992564)
Bss_00992564 NFS_COPY_NAME(bss_00992564) = {};

NFS_COPY_BSS(0x0099256C)
Bss_0099256C NFS_COPY_NAME(bss_0099256C) = {};

NFS_COPY_BSS(0x00992574)
Bss_00992574 NFS_COPY_NAME(bss_00992574) = {};

NFS_COPY_BSS(0x0099257C)
Bss_0099257C NFS_COPY_NAME(bss_0099257C) = {};

NFS_COPY_BSS(0x0099258C)
Bss_0099258C NFS_COPY_NAME(bss_0099258C) = {};

NFS_COPY_BSS(0x00992594)
Bss_00992594 NFS_COPY_NAME(bss_00992594) = {};

NFS_COPY_BSS(0x0099259C)
Bss_0099259C NFS_COPY_NAME(bss_0099259C) = {};

NFS_COPY_BSS(0x009925A4)
Bss_009925A4 NFS_COPY_NAME(bss_009925A4) = {};

NFS_COPY_BSS(0x009925CC)
Bss_009925CC NFS_COPY_NAME(bss_009925CC) = {};

NFS_COPY_BSS(0x009925F4)
Bss_009925F4 NFS_COPY_NAME(bss_009925F4) = {};

NFS_COPY_BSS(0x0099261C)
Bss_0099261C NFS_COPY_NAME(bss_0099261C) = {};

NFS_COPY_BSS(0x00992624)
Bss_00992624 NFS_COPY_NAME(bss_00992624) = {};

NFS_COPY_BSS(0x0099262C)
Bss_0099262C NFS_COPY_NAME(bss_0099262C) = {};

NFS_COPY_BSS(0x0099263C)
Bss_0099263C NFS_COPY_NAME(bss_0099263C) = {};

NFS_COPY_BSS(0x00992644)
Bss_00992644 NFS_COPY_NAME(bss_00992644) = {};

NFS_COPY_BSS(0x0099264C)
Bss_0099264C NFS_COPY_NAME(bss_0099264C) = {};

NFS_COPY_BSS(0x0099265C)
Bss_0099265C NFS_COPY_NAME(bss_0099265C) = {};

NFS_COPY_BSS(0x0099266C)
Bss_0099266C NFS_COPY_NAME(bss_0099266C) = {};

NFS_COPY_BSS(0x00992680)
Bss_00992680 NFS_COPY_NAME(bss_00992680) = {};

NFS_COPY_BSS(0x00992690)
Bss_00992690 NFS_COPY_NAME(bss_00992690) = {};

NFS_COPY_BSS(0x009926A0)
Bss_009926A0 NFS_COPY_NAME(bss_009926A0) = {};

NFS_COPY_BSS(0x009926B0)
Bss_009926B0 NFS_COPY_NAME(bss_009926B0) = {};

NFS_COPY_BSS(0x009926B8)
Bss_009926B8 NFS_COPY_NAME(bss_009926B8) = {};

NFS_COPY_BSS(0x009926F4)
Bss_009926F4 NFS_COPY_NAME(bss_009926F4) = {};

NFS_COPY_BSS(0x00992700)
Bss_00992700 NFS_COPY_NAME(bss_00992700) = {};

NFS_COPY_BSS(0x00992710)
Bss_00992710 NFS_COPY_NAME(bss_00992710) = {};


NFS_COPY_BSS(0x00993C44)
Bss_00993C44 NFS_COPY_NAME(bss_00993C44) = {};

NFS_COPY_BSS(0x00993C60)
Bss_00993C60 NFS_COPY_NAME(bss_00993C60) = {};

NFS_COPY_BSS(0x00993C68)
Bss_00993C68 NFS_COPY_NAME(bss_00993C68) = {};

NFS_COPY_BSS(0x00993C78)
Bss_00993C78 NFS_COPY_NAME(bss_00993C78) = {};

NFS_COPY_BSS(0x00993C90)
Bss_00993C90 NFS_COPY_NAME(bss_00993C90) = {};

NFS_COPY_BSS(0x00993CA8)
Bss_00993CA8 NFS_COPY_NAME(bss_00993CA8) = {};

NFS_COPY_BSS(0x00993CC0)
Bss_00993CC0 NFS_COPY_NAME(bss_00993CC0) = {};

NFS_COPY_BSS(0x00993CD8)
Bss_00993CD8 NFS_COPY_NAME(bss_00993CD8) = {};

NFS_COPY_BSS(0x00993F08)
Bss_00993F08 NFS_COPY_NAME(bss_00993F08) = {};

NFS_COPY_BSS(0x00993F1C)
uint32_t NFS_COPY_NAME(bss_00993F1C) = {};

NFS_COPY_BSS(0x00993F20)
uint32_t NFS_COPY_NAME(bss_00993F20) = {};

NFS_COPY_BSS(0x00993F24)
Bss_00993F24 NFS_COPY_NAME(bss_00993F24) = {};

NFS_COPY_BSS(0x00993F28)
Bss_00993F28 NFS_COPY_NAME(bss_00993F28) = {};

NFS_COPY_BSS(0x00993F34)
float NFS_COPY_NAME(bss_00993F34) = {};

NFS_COPY_BSS(0x00993F38)
float NFS_COPY_NAME(bss_00993F38) = {};

NFS_COPY_BSS(0x00993F3C)
float NFS_COPY_NAME(bss_00993F3C) = {};

NFS_COPY_BSS(0x00993F40)
uint32_t NFS_COPY_NAME(bss_00993F40) = {};

NFS_COPY_BSS(0x00993F44)
uint32_t NFS_COPY_NAME(bss_00993F44) = {};

NFS_COPY_BSS(0x00993F48)
float NFS_COPY_NAME(bss_00993F48) = {};

NFS_COPY_BSS(0x00993F4C)
uint32_t NFS_COPY_NAME(bss_00993F4C) = {};

NFS_COPY_BSS(0x00993F50)
uint32_t NFS_COPY_NAME(bss_00993F50) = {};

NFS_COPY_BSS(0x00993F54)
uint32_t NFS_COPY_NAME(bss_00993F54) = {};

NFS_COPY_BSS(0x00993F58)
uint32_t NFS_COPY_NAME(bss_00993F58) = {};

NFS_COPY_BSS(0x00993F5C)
uint32_t NFS_COPY_NAME(bss_00993F5C) = {};

NFS_COPY_BSS(0x009B0898)
uint32_t NFS_COPY_NAME(bss_009B0898) = {};

NFS_COPY_BSS(0x009B089C)
constinit AiRpmCurveOverrideStorage NFS_COPY_NAME(alternateAiRpmCurveOverride) = {};
NFS_COPY_ALIAS(bss_009B089C, alternateAiRpmCurveOverride, 0);

NFS_COPY_BSS(0x009B3640)
uint32_t NFS_COPY_NAME(bss_009B3640) = {};

NFS_COPY_BSS(0x009B3644)
uint32_t NFS_COPY_NAME(bss_009B3644) = {};

NFS_COPY_BSS(0x009B3648)
uint32_t NFS_COPY_NAME(bss_009B3648) = {};

NFS_COPY_BSS(0x009B364C)
uint32_t NFS_COPY_NAME(bss_009B364C) = {};

NFS_COPY_BSS(0x009B3650)
uint32_t NFS_COPY_NAME(bss_009B3650) = {};

NFS_COPY_BSS(0x009B3654)
uint32_t NFS_COPY_NAME(bss_009B3654) = {};

NFS_COPY_BSS(0x009B3658)
uint32_t NFS_COPY_NAME(bss_009B3658) = {};

NFS_COPY_BSS(0x009B365C)
uint32_t NFS_COPY_NAME(bss_009B365C) = {};

NFS_COPY_BSS(0x009B3660)
uint32_t NFS_COPY_NAME(bss_009B3660) = {};

NFS_COPY_BSS(0x009B3664)
uint32_t NFS_COPY_NAME(bss_009B3664) = {};

NFS_COPY_BSS(0x009B3668)
uint32_t NFS_COPY_NAME(bss_009B3668) = {};

NFS_COPY_BSS(0x009B366C)
uint32_t NFS_COPY_NAME(bss_009B366C) = {};

NFS_COPY_BSS(0x009C1AB4)
uint32_t NFS_COPY_NAME(bss_009C1AB4) = {};

NFS_COPY_BSS(0x009C1AB8)
NfsPtr NFS_COPY_NAME(bss_009C1AB8) = {};

NFS_COPY_BSS(0x009C1ABC)
uint32_t NFS_COPY_NAME(bss_009C1ABC) = {};

NFS_COPY_BSS(0x009C1AC0)
Bss_009C1AC0 NFS_COPY_NAME(bss_009C1AC0) = {};

NFS_COPY_BSS(0x009C1AC4)
uint32_t NFS_COPY_NAME(bss_009C1AC4) = {};

NFS_COPY_BSS(0x009C1AC8)
Bss_009C1AC8 NFS_COPY_NAME(bss_009C1AC8) = {};

NFS_COPY_BSS(0x009C1ACC)
uint32_t NFS_COPY_NAME(bss_009C1ACC) = {};

NFS_COPY_BSS(0x009C1AD0)
uint32_t NFS_COPY_NAME(bss_009C1AD0) = {};

NFS_COPY_BSS(0x009C1AD4)
uint32_t NFS_COPY_NAME(bss_009C1AD4) = {};

NFS_COPY_BSS(0x009C1AD8)
uint32_t NFS_COPY_NAME(bss_009C1AD8) = {};

NFS_COPY_BSS(0x009C1ADC)
uint32_t NFS_COPY_NAME(bss_009C1ADC) = {};

NFS_COPY_BSS(0x009C1AE0)
NfsCodePtr NFS_COPY_NAME(bss_009C1AE0) = {};

NFS_COPY_BSS(0x009C1AE4)
NfsPtr NFS_COPY_NAME(bss_009C1AE4) = {};

NFS_COPY_BSS(0x009C1AE8)
uint32_t NFS_COPY_NAME(bss_009C1AE8) = {};

NFS_COPY_BSS(0x009C1AEC)
NfsPtr NFS_COPY_NAME(bss_009C1AEC) = {};

NFS_COPY_BSS(0x009C1AF0)
uint32_t NFS_COPY_NAME(bss_009C1AF0) = {};

NFS_COPY_BSS(0x009C1AF4)
NfsPtr NFS_COPY_NAME(bss_009C1AF4) = {};

NFS_COPY_BSS(0x009C1AF8)
uint32_t NFS_COPY_NAME(bss_009C1AF8) = {};

NFS_COPY_BSS(0x009C1AFC)
Bss_009C1AFC NFS_COPY_NAME(bss_009C1AFC) = {};

NFS_COPY_BSS(0x009C1B08)
Bss_009C1B08 NFS_COPY_NAME(bss_009C1B08) = {};

NFS_COPY_BSS(0x009C1B0C)
Bss_009C1B0C NFS_COPY_NAME(bss_009C1B0C) = {};

NFS_COPY_BSS(0x009C1B28)
uint32_t NFS_COPY_NAME(bss_009C1B28) = {};

NFS_COPY_BSS(0x009C1B2C)
uint32_t NFS_COPY_NAME(bss_009C1B2C) = {};

NFS_COPY_BSS(0x009C1B30)
Bss_009C1B30 NFS_COPY_NAME(bss_009C1B30) = {};

NFS_COPY_BSS(0x009C1B34)
Bss_009C1B34 NFS_COPY_NAME(bss_009C1B34) = {};

NFS_COPY_BSS(0x009C1B50)
NfsPtr NFS_COPY_NAME(bss_009C1B50) = {};

NFS_COPY_BSS(0x009C1B58)
uint32_t NFS_COPY_NAME(bss_009C1B58) = {};

NFS_COPY_BSS(0x009C1B5C)
NfsPtr NFS_COPY_NAME(bss_009C1B5C) = {};

NFS_COPY_BSS(0x009C1B60)
Bss_009C1B60 NFS_COPY_NAME(bss_009C1B60) = {};

NFS_COPY_BSS(0x009C1B68)
Bss_009C1B68 NFS_COPY_NAME(bss_009C1B68) = {};

NFS_COPY_BSS(0x009C1BE8)
NfsPtr NFS_COPY_NAME(bss_009C1BE8) = {};

NFS_COPY_BSS(0x009C1BEC)
Group_009C1BEC NFS_COPY_NAME(group_009C1BEC) = {};
NFS_COPY_ALIAS(bss_009C1BEC, group_009C1BEC, 0);
NFS_COPY_ALIAS(bss_009C1BF1, group_009C1BEC, 5);
NFS_COPY_ALIAS(bss_009C1BF2, group_009C1BEC, 6);
NFS_COPY_ALIAS(bss_009C1BF3, group_009C1BEC, 7);

NFS_COPY_BSS(0x009C1C10)
uint32_t NFS_COPY_NAME(bss_009C1C10) = {};

NFS_COPY_BSS(0x009C1C14)
uint32_t NFS_COPY_NAME(bss_009C1C14) = {};

NFS_COPY_BSS(0x009C1C18)
uint32_t NFS_COPY_NAME(bss_009C1C18) = {};

NFS_COPY_BSS(0x009C1C1C)
NfsCodePtr NFS_COPY_NAME(bss_009C1C1C) = {};

NFS_COPY_BSS(0x009C1C20)
uint32_t NFS_COPY_NAME(bss_009C1C20) = {};

NFS_COPY_BSS(0x009C1C24)
Bss_009C1C24 NFS_COPY_NAME(bss_009C1C24) = {};

NFS_COPY_BSS(0x009C1C28)
uint32_t NFS_COPY_NAME(bss_009C1C28) = {};

NFS_COPY_BSS(0x009C1C2C)
Bss_009C1C2C NFS_COPY_NAME(bss_009C1C2C) = {};

NFS_COPY_BSS(0x009C1C30)
NfsPtr NFS_COPY_NAME(bss_009C1C30) = {};

NFS_COPY_BSS(0x009C1C34)
NfsPtr NFS_COPY_NAME(bss_009C1C34) = {};

NFS_COPY_BSS(0x009C1C38)
uint32_t NFS_COPY_NAME(bss_009C1C38) = {};

NFS_COPY_BSS(0x009C1C3C)
uint32_t NFS_COPY_NAME(bss_009C1C3C) = {};

NFS_COPY_BSS(0x009C1C40)
Bss_009C1C40 NFS_COPY_NAME(bss_009C1C40) = {};

NFS_COPY_BSS(0x009C1FD8)
Bss_009C1FD8 NFS_COPY_NAME(bss_009C1FD8) = {};

NFS_COPY_BSS(0x009C1FDC)
uint32_t NFS_COPY_NAME(bss_009C1FDC) = {};

NFS_COPY_BSS(0x009C1FE0)
uint32_t NFS_COPY_NAME(bss_009C1FE0) = {};

NFS_COPY_BSS(0x009C1FE4)
uint32_t NFS_COPY_NAME(bss_009C1FE4) = {};

NFS_COPY_BSS(0x009C2000)
uint8_t bss_009C2000[12] __asm__("bss_009C2000") = {};

NFS_COPY_BSS(0x009C200C)
float NFS_COPY_NAME(bss_009C200C) = {};

NFS_COPY_BSS(0x009C2010)
Group_009C2010 NFS_COPY_NAME(group_009C2010) = {};
NFS_COPY_ALIAS(bss_009C2010, group_009C2010, 0);
NFS_COPY_ALIAS(bss_009C2011, group_009C2010, 1);
NFS_COPY_ALIAS(bss_009C2012, group_009C2010, 2);

NFS_COPY_BSS(0x009C2014)
uint32_t NFS_COPY_NAME(bss_009C2014) = {};

NFS_COPY_BSS(0x009C2018)
Bss_009C2018 NFS_COPY_NAME(bss_009C2018) = {};

NFS_COPY_BSS(0x009C21D4)
uint32_t NFS_COPY_NAME(bss_009C21D4) = {};

NFS_COPY_BSS(0x009C21D8)
uint32_t NFS_COPY_NAME(bss_009C21D8) = {};

NFS_COPY_BSS(0x009C21DC)
uint32_t NFS_COPY_NAME(bss_009C21DC) = {};

NFS_COPY_BSS(0x009C21E0)
uint32_t NFS_COPY_NAME(bss_009C21E0) = {};

NFS_COPY_BSS(0x009C21E4)
uint32_t NFS_COPY_NAME(bss_009C21E4) = {};

NFS_COPY_BSS(0x009C21E8)
uint32_t NFS_COPY_NAME(bss_009C21E8) = {};

NFS_COPY_BSS(0x009C21EC)
uint32_t NFS_COPY_NAME(bss_009C21EC) = {};

NFS_COPY_BSS(0x009C21F0)
uint32_t NFS_COPY_NAME(bss_009C21F0) = {};

NFS_COPY_BSS(0x009C21F8)
uint32_t NFS_COPY_NAME(bss_009C21F8) = {};

NFS_COPY_BSS(0x009C21FC)
Bss_009C21FC NFS_COPY_NAME(bss_009C21FC) = {};

NFS_COPY_BSS(0x009C2248)
uint32_t NFS_COPY_NAME(bss_009C2248) = {};

NFS_COPY_BSS(0x009C224C)
Group_009C224C NFS_COPY_NAME(group_009C224C) = {};
NFS_COPY_ALIAS(bss_009C224C, group_009C224C, 0);
NFS_COPY_ALIAS(bss_009C2251, group_009C224C, 5);

NFS_COPY_BSS(0x009C2254)
Bss_009C2254 NFS_COPY_NAME(bss_009C2254) = {};

NFS_COPY_BSS(0x009C225C)
Bss_009C225C NFS_COPY_NAME(bss_009C225C) = {};

NFS_COPY_BSS(0x009C2268)
uint32_t NFS_COPY_NAME(bss_009C2268) = {};

NFS_COPY_BSS(0x009C2284)
uint32_t NFS_COPY_NAME(bss_009C2284) = {};

NFS_COPY_BSS(0x009C22E8)
Bss_009C22E8 NFS_COPY_NAME(bss_009C22E8) = {};

NFS_COPY_BSS(0x009C22F0)
uint32_t NFS_COPY_NAME(bss_009C22F0) = {};

NFS_COPY_BSS(0x009C22F4)
uint32_t NFS_COPY_NAME(bss_009C22F4) = {};

NFS_COPY_BSS(0x009C22F8)
uint32_t NFS_COPY_NAME(bss_009C22F8) = {};

NFS_COPY_BSS(0x009C22FC)
uint32_t NFS_COPY_NAME(bss_009C22FC) = {};

NFS_COPY_BSS(0x009C2300)
NfsPtr NFS_COPY_NAME(bss_009C2300) = {};

NFS_COPY_BSS(0x009C2304)
NfsPtr NFS_COPY_NAME(bss_009C2304) = {};

NFS_COPY_BSS(0x009C2308)
uint32_t NFS_COPY_NAME(bss_009C2308) = {};

NFS_COPY_BSS(0x009C230C)
audio::MixerSettingsStorage NFS_COPY_NAME(mixerSettingsStorage) = {};
NFS_COPY_ALIAS(bss_009C230C, mixerSettingsStorage, 0);
NFS_COPY_ALIAS(bss_009C2314, mixerSettingsStorage, 8);
NFS_COPY_ALIAS(group_009C2318, mixerSettingsStorage, 0xc);
NFS_COPY_ALIAS(bss_009C2318, mixerSettingsStorage, 0xc);
NFS_COPY_ALIAS(bss_009C2319, mixerSettingsStorage, 0xd);
NFS_COPY_ALIAS(bss_009C231A, mixerSettingsStorage, 0xe);

NFS_COPY_BSS(0x009C231C)
Group_009C231C NFS_COPY_NAME(group_009C231C) = {};
NFS_COPY_ALIAS(bss_009C231C, group_009C231C, 0);
NFS_COPY_ALIAS(bss_009C231E, group_009C231C, 2);

NFS_COPY_BSS(0x009C2320)
uint32_t NFS_COPY_NAME(bss_009C2320) = {};

NFS_COPY_BSS(0x009C2324)
uint32_t NFS_COPY_NAME(bss_009C2324) = {};

NFS_COPY_BSS(0x009C2524)
NfsCodePtr NFS_COPY_NAME(bss_009C2524) = {};

NFS_COPY_BSS(0x009C2528)
NfsCodePtr NFS_COPY_NAME(bss_009C2528) = {};

NFS_COPY_BSS(0x009C252C)
NfsCodePtr NFS_COPY_NAME(bss_009C252C) = {};

NFS_COPY_BSS(0x009C2530)
NfsCodePtr NFS_COPY_NAME(bss_009C2530) = {};

NFS_COPY_BSS(0x009C2534)
NfsCodePtr NFS_COPY_NAME(bss_009C2534) = {};

NFS_COPY_BSS(0x009C2538)
Bss_009C2538 NFS_COPY_NAME(bss_009C2538) = {};

NFS_COPY_BSS(0x009C253C)
NfsCodePtr NFS_COPY_NAME(bss_009C253C) = {};

NFS_COPY_BSS(0x009C2540)
Bss_009C2540 NFS_COPY_NAME(bss_009C2540) = {};

NFS_COPY_BSS(0x009C2544)
Bss_009C2544 NFS_COPY_NAME(bss_009C2544) = {};

NFS_COPY_BSS(0x009C2968)
uint32_t NFS_COPY_NAME(bss_009C2968) = {};

NFS_COPY_BSS(0x009C296C)
uint32_t NFS_COPY_NAME(bss_009C296C) = {};

NFS_COPY_BSS(0x009C2970)
uint32_t NFS_COPY_NAME(bss_009C2970) = {};

NFS_COPY_BSS(0x009C2978)
uint32_t NFS_COPY_NAME(bss_009C2978) = {};

NFS_COPY_BSS(0x009C297C)
uint32_t NFS_COPY_NAME(bss_009C297C) = {};

NFS_COPY_BSS(0x009C2984)
uint32_t NFS_COPY_NAME(bss_009C2984) = {};

NFS_COPY_BSS(0x009C2988)
uint32_t NFS_COPY_NAME(bss_009C2988) = {};

NFS_COPY_BSS(0x009C298C)
uint32_t NFS_COPY_NAME(bss_009C298C) = {};

NFS_COPY_BSS(0x009C2990)
uint32_t NFS_COPY_NAME(bss_009C2990) = {};

NFS_COPY_BSS(0x009C2994)
uint32_t NFS_COPY_NAME(bss_009C2994) = {};

NFS_COPY_BSS(0x009C2998)
uint32_t NFS_COPY_NAME(bss_009C2998) = {};

NFS_COPY_BSS(0x009C299C)
Bss_009C299C NFS_COPY_NAME(bss_009C299C) = {};

NFS_COPY_BSS(0x009C29A8)
NfsPtr NFS_COPY_NAME(bss_009C29A8) = {};

NFS_COPY_BSS(0x009C29AC)
NfsPtr NFS_COPY_NAME(bss_009C29AC) = {};

NFS_COPY_BSS(0x009C29B4)
NfsPtr NFS_COPY_NAME(bss_009C29B4) = {};

NFS_COPY_BSS(0x009C29B8)
uint32_t NFS_COPY_NAME(bss_009C29B8) = {};

NFS_COPY_BSS(0x009C29BC)
uint32_t NFS_COPY_NAME(bss_009C29BC) = {};

NFS_COPY_BSS(0x009C29C0)
uint32_t NFS_COPY_NAME(bss_009C29C0) = {};

NFS_COPY_BSS(0x009C29C4)
uint32_t NFS_COPY_NAME(bss_009C29C4) = {};

NFS_COPY_BSS(0x009C29C8)
uint32_t NFS_COPY_NAME(bss_009C29C8) = {};

NFS_COPY_BSS(0x009C29CC)
uint32_t NFS_COPY_NAME(bss_009C29CC) = {};

NFS_COPY_BSS(0x009C29D0)
Bss_009C29D0 NFS_COPY_NAME(bss_009C29D0) = {};

NFS_COPY_BSS(0x009C29D4)
NfsPtr NFS_COPY_NAME(bss_009C29D4) = {};

NFS_COPY_BSS(0x009C29D8)
NfsPtr NFS_COPY_NAME(bss_009C29D8) = {};

NFS_COPY_BSS(0x009C29DC)
Group_009C29DC NFS_COPY_NAME(group_009C29DC) = {};
NFS_COPY_ALIAS(bss_009C29DC, group_009C29DC, 0);
NFS_COPY_ALIAS(bss_009C29DD, group_009C29DC, 1);
NFS_COPY_ALIAS(bss_009C29DE, group_009C29DC, 2);

NFS_COPY_BSS(0x009C29E0)
Bss_009C29E0 NFS_COPY_NAME(bss_009C29E0) = {};

NFS_COPY_BSS(0x009C29E4)
NfsPtr NFS_COPY_NAME(bss_009C29E4) = {};

NFS_COPY_BSS(0x009C29E8)
uint32_t NFS_COPY_NAME(bss_009C29E8) = {};

NFS_COPY_BSS(0x009C29EC)
uint32_t NFS_COPY_NAME(bss_009C29EC) = {};

NFS_COPY_BSS(0x009C29F0)
Bss_009C29F0 NFS_COPY_NAME(bss_009C29F0) = {};

NFS_COPY_BSS(0x009C29F4)
uint32_t NFS_COPY_NAME(bss_009C29F4) = {};

NFS_COPY_BSS(0x009C29F8)
Bss_009C29F8 NFS_COPY_NAME(bss_009C29F8) = {};

NFS_COPY_BSS(0x009C2A18)
uint32_t NFS_COPY_NAME(bss_009C2A18) = {};

NFS_COPY_BSS(0x009C2A1C)
uint32_t NFS_COPY_NAME(bss_009C2A1C) = {};

NFS_COPY_BSS(0x009C2BF4)
uint32_t NFS_COPY_NAME(bss_009C2BF4) = {};

NFS_COPY_BSS(0x009C2BF8)
uint32_t NFS_COPY_NAME(bss_009C2BF8) = {};

NFS_COPY_BSS(0x009C2C0C)
uint32_t NFS_COPY_NAME(bss_009C2C0C) = {};

NFS_COPY_BSS(0x009C2C20)
Bss_009C2C20 NFS_COPY_NAME(bss_009C2C20) = {};

NFS_COPY_BSS(0x009C3128)
Bss_009C3128 NFS_COPY_NAME(bss_009C3128) = {};

NFS_COPY_BSS(0x009C31A8)
Bss_009C31A8 NFS_COPY_NAME(bss_009C31A8) = {};

}  // namespace nfs::copy
