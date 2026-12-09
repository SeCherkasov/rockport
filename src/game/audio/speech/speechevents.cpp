#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/legacy/csis_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio::pursuit_speech {

namespace labels {
#define PURSUIT_SPEECH_ROW(event, label, registryTag, entryTag, receiver) \
    extern const char event[] __asm__(#label);
#include "game/audio/speech/pursuit_speech_catalog.inc"
#undef PURSUIT_SPEECH_ROW
}  // namespace labels

alignas(4) constinit CsisLookupDescriptor descriptors[kEventCount] = {
#define PURSUIT_SPEECH_ROW(event, label, registryTag, entryTag, receiver) \
    {labels::event, registryTag, entryTag},
#include "game/audio/speech/pursuit_speech_catalog.inc"
#undef PURSUIT_SPEECH_ROW
};

}  // namespace nfs::audio::pursuit_speech

namespace nfs::audio {
namespace {

// The object that receives descriptor [i]. Order is the file's own; index i
// here pairs with descriptor i above. Held as addresses rather than as
// pointers: nothing here dereferences them, and a pointer would only invite
// the compiler to reason about objects it cannot see.
const unsigned kReceivers[] = {
#define PURSUIT_SPEECH_ROW(event, label, registryTag, entryTag, receiver) NFS_AT_INT(receiver),
#include "game/audio/speech/pursuit_speech_catalog.inc"
#undef PURSUIT_SPEECH_ROW
};

static_assert(sizeof(kReceivers) / sizeof(kReceivers[0]) ==
              pursuit_speech::kEventCount);

// 0x0083196B, thiscall with one stack argument, ret 4. What it does with the
// descriptor is not established here — it is still the original's.
unsigned Register(void* receiver, const CsisLookupDescriptor* desc) {
    return ::nfs::audio::MessageBankDirectoryLookup::FindFunctionLocked(receiver, desc);
}

}  // namespace

unsigned Audio_RegisterPursuitSpeechEvents() {
    unsigned result = 0;
    for (unsigned i = 0; i < pursuit_speech::kEventCount; ++i) {
        result |= Register(reinterpret_cast<void*>(kReceivers[i]),
                           pursuit_speech::DescriptorFor(i));
    }
    return result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006fd6b0, nfs::audio::Audio_RegisterPursuitSpeechEvents);
NFS_DIAGNOSTIC_CODE(0x006fd6b0, nfs::audio::Audio_RegisterPursuitSpeechEvents);

// The startup entries match the pursuit receiver slots above, in the same order.
NFS_BIND_CODE(0x00889300, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Acknowledge>{}>);
NFS_DIAGNOSTIC_CODE(0x00889300, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Acknowledge>{}>);
NFS_BIND_CODE(0x00889310, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_Spotter>{}>);
NFS_DIAGNOSTIC_CODE(0x00889310, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_Spotter>{}>);
NFS_BIND_CODE(0x00889320, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SpotterWanted>{}>);
NFS_DIAGNOSTIC_CODE(0x00889320, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SpotterWanted>{}>);
NFS_BIND_CODE(0x00889330, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SpotterReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889330, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SpotterReply>{}>);
NFS_BIND_CODE(0x00889340, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_AttmptVehStp>{}>);
NFS_DIAGNOSTIC_CODE(0x00889340, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_AttmptVehStp>{}>);
NFS_BIND_CODE(0x00889350, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispGoAhead>{}>);
NFS_DIAGNOSTIC_CODE(0x00889350, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispGoAhead>{}>);
NFS_BIND_CODE(0x00889360, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_PrimaryEngage>{}>);
NFS_DIAGNOSTIC_CODE(0x00889360, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_PrimaryEngage>{}>);
NFS_BIND_CODE(0x00889370, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_InitPursuit>{}>);
NFS_DIAGNOSTIC_CODE(0x00889370, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_InitPursuit>{}>);
NFS_BIND_CODE(0x00889380, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SuspectConfirmed>{}>);
NFS_DIAGNOSTIC_CODE(0x00889380, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SuspectConfirmed>{}>);
NFS_BIND_CODE(0x00889390, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_ReInitPursuit>{}>);
NFS_DIAGNOSTIC_CODE(0x00889390, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_ReInitPursuit>{}>);
NFS_BIND_CODE(0x008893a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_VehicleReport>{}>);
NFS_DIAGNOSTIC_CODE(0x008893a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_VehicleReport>{}>);
NFS_BIND_CODE(0x008893b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_VehicleReportTag>{}>);
NFS_DIAGNOSTIC_CODE(0x008893b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_VehicleReportTag>{}>);
NFS_BIND_CODE(0x008893c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispVehDescrip>{}>);
NFS_DIAGNOSTIC_CODE(0x008893c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispVehDescrip>{}>);
NFS_BIND_CODE(0x008893d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispVehDescripVinyls>{}>);
NFS_DIAGNOSTIC_CODE(0x008893d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispVehDescripVinyls>{}>);
NFS_BIND_CODE(0x008893e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispNoVehDescrip>{}>);
NFS_DIAGNOSTIC_CODE(0x008893e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispNoVehDescrip>{}>);
NFS_BIND_CODE(0x008893f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispCustPaint>{}>);
NFS_DIAGNOSTIC_CODE(0x008893f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_DispCustPaint>{}>);
NFS_BIND_CODE(0x00889400, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_MoreDetails>{}>);
NFS_DIAGNOSTIC_CODE(0x00889400, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_MoreDetails>{}>);
NFS_BIND_CODE(0x00889410, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_LocationReport>{}>);
NFS_DIAGNOSTIC_CODE(0x00889410, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_LocationReport>{}>);
NFS_BIND_CODE(0x00889420, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_BullhornPrefix>{}>);
NFS_DIAGNOSTIC_CODE(0x00889420, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_BullhornPrefix>{}>);
NFS_BIND_CODE(0x00889430, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_Bullhorn>{}>);
NFS_DIAGNOSTIC_CODE(0x00889430, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_Bullhorn>{}>);
NFS_BIND_CODE(0x00889440, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SelfStrategy>{}>);
NFS_DIAGNOSTIC_CODE(0x00889440, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_SelfStrategy>{}>);
NFS_BIND_CODE(0x00889450, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_InitialCallForBU>{}>);
NFS_DIAGNOSTIC_CODE(0x00889450, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_InitialCallForBU>{}>);
NFS_BIND_CODE(0x00889460, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_InitialCallForBU_MS>{}>);
NFS_DIAGNOSTIC_CODE(0x00889460, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Setup_InitialCallForBU_MS>{}>);
NFS_BIND_CODE(0x00889470, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_CallForBU>{}>);
NFS_DIAGNOSTIC_CODE(0x00889470, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_CallForBU>{}>);
NFS_BIND_CODE(0x00889480, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_UnitBUReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889480, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_UnitBUReply>{}>);
NFS_BIND_CODE(0x00889490, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispBackupReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889490, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispBackupReply>{}>);
NFS_BIND_CODE(0x008894a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_CallForSwarming>{}>);
NFS_DIAGNOSTIC_CODE(0x008894a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_CallForSwarming>{}>);
NFS_BIND_CODE(0x008894b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispBUETA>{}>);
NFS_DIAGNOSTIC_CODE(0x008894b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispBUETA>{}>);
NFS_BIND_CODE(0x008894c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispHeliBUETA>{}>);
NFS_DIAGNOSTIC_CODE(0x008894c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispHeliBUETA>{}>);
NFS_BIND_CODE(0x008894d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_BUReminder>{}>);
NFS_DIAGNOSTIC_CODE(0x008894d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_BUReminder>{}>);
NFS_BIND_CODE(0x008894e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_NegativeBUReply>{}>);
NFS_DIAGNOSTIC_CODE(0x008894e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_NegativeBUReply>{}>);
NFS_BIND_CODE(0x008894f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispBackupUpdate>{}>);
NFS_DIAGNOSTIC_CODE(0x008894f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_DispBackupUpdate>{}>);
NFS_BIND_CODE(0x00889500, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_BUArrives>{}>);
NFS_DIAGNOSTIC_CODE(0x00889500, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Backup_BUArrives>{}>);
NFS_BIND_CODE(0x00889510, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_CallForRB>{}>);
NFS_DIAGNOSTIC_CODE(0x00889510, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_CallForRB>{}>);
NFS_BIND_CODE(0x00889520, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBReminder>{}>);
NFS_DIAGNOSTIC_CODE(0x00889520, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBReminder>{}>);
NFS_BIND_CODE(0x00889530, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_NegativeRBReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889530, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_NegativeRBReply>{}>);
NFS_BIND_CODE(0x00889540, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispRBReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889540, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispRBReply>{}>);
NFS_BIND_CODE(0x00889550, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispRBUpdate>{}>);
NFS_DIAGNOSTIC_CODE(0x00889550, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispRBUpdate>{}>);
NFS_BIND_CODE(0x00889560, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_PursuitApproaching>{}>);
NFS_DIAGNOSTIC_CODE(0x00889560, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_PursuitApproaching>{}>);
NFS_BIND_CODE(0x00889570, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBApproach>{}>);
NFS_DIAGNOSTIC_CODE(0x00889570, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBApproach>{}>);
NFS_BIND_CODE(0x00889580, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBEngage>{}>);
NFS_DIAGNOSTIC_CODE(0x00889580, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBEngage>{}>);
NFS_BIND_CODE(0x00889590, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBAverted>{}>);
NFS_DIAGNOSTIC_CODE(0x00889590, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBAverted>{}>);
NFS_BIND_CODE(0x008895a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_CallForRB_sub>{}>);
NFS_DIAGNOSTIC_CODE(0x008895a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_CallForRB_sub>{}>);
NFS_BIND_CODE(0x008895b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispSubRB>{}>);
NFS_DIAGNOSTIC_CODE(0x008895b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::StaticRoadblock_DispSubRB>{}>);
NFS_BIND_CODE(0x008895c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_CallForSafety>{}>);
NFS_DIAGNOSTIC_CODE(0x008895c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_CallForSafety>{}>);
NFS_BIND_CODE(0x008895d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_ProjectileLaunch>{}>);
NFS_DIAGNOSTIC_CODE(0x008895d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_ProjectileLaunch>{}>);
NFS_BIND_CODE(0x008895e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_ProjectileHit>{}>);
NFS_DIAGNOSTIC_CODE(0x008895e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_ProjectileHit>{}>);
NFS_BIND_CODE(0x008895f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_ProjectileMiss>{}>);
NFS_DIAGNOSTIC_CODE(0x008895f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Projectile_ProjectileMiss>{}>);
NFS_BIND_CODE(0x00889600, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_InitStrategy>{}>);
NFS_DIAGNOSTIC_CODE(0x00889600, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_InitStrategy>{}>);
NFS_BIND_CODE(0x00889610, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPosition>{}>);
NFS_DIAGNOSTIC_CODE(0x00889610, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPosition>{}>);
NFS_BIND_CODE(0x00889620, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPositionRem>{}>);
NFS_DIAGNOSTIC_CODE(0x00889620, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPositionRem>{}>);
NFS_BIND_CODE(0x00889630, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_StrategyExecute>{}>);
NFS_DIAGNOSTIC_CODE(0x00889630, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_StrategyExecute>{}>);
NFS_BIND_CODE(0x00889640, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_AnticipateFail>{}>);
NFS_DIAGNOSTIC_CODE(0x00889640, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_AnticipateFail>{}>);
NFS_BIND_CODE(0x00889650, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_AnticipateSuccess>{}>);
NFS_DIAGNOSTIC_CODE(0x00889650, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_AnticipateSuccess>{}>);
NFS_BIND_CODE(0x00889660, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_OutcomeFail>{}>);
NFS_DIAGNOSTIC_CODE(0x00889660, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_OutcomeFail>{}>);
NFS_BIND_CODE(0x00889670, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_StrategyReset>{}>);
NFS_DIAGNOSTIC_CODE(0x00889670, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Outcome_StrategyReset>{}>);
NFS_BIND_CODE(0x00889680, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_BullhornArrest>{}>);
NFS_DIAGNOSTIC_CODE(0x00889680, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_BullhornArrest>{}>);
NFS_BIND_CODE(0x00889690, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_Arrest>{}>);
NFS_DIAGNOSTIC_CODE(0x00889690, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_Arrest>{}>);
NFS_BIND_CODE(0x008896a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_DispArrestReply>{}>);
NFS_DIAGNOSTIC_CODE(0x008896a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_DispArrestReply>{}>);
NFS_BIND_CODE(0x008896b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>{}>);
NFS_DIAGNOSTIC_CODE(0x008896b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>{}>);
NFS_BIND_CODE(0x008896c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Civi>{}>);
NFS_DIAGNOSTIC_CODE(0x008896c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Civi>{}>);
NFS_BIND_CODE(0x008896d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Spin>{}>);
NFS_DIAGNOSTIC_CODE(0x008896d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Spin>{}>);
NFS_BIND_CODE(0x008896e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Air>{}>);
NFS_DIAGNOSTIC_CODE(0x008896e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Air>{}>);
NFS_BIND_CODE(0x008896f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Flip>{}>);
NFS_DIAGNOSTIC_CODE(0x008896f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Flip>{}>);
NFS_BIND_CODE(0x00889700, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursuitUpdate>{}>);
NFS_DIAGNOSTIC_CODE(0x00889700, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursuitUpdate>{}>);
NFS_BIND_CODE(0x00889710, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_PursuitUpdateRep>{}>);
NFS_DIAGNOSTIC_CODE(0x00889710, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_PursuitUpdateRep>{}>);
NFS_BIND_CODE(0x00889720, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Disp911Report>{}>);
NFS_DIAGNOSTIC_CODE(0x00889720, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Disp911Report>{}>);
NFS_BIND_CODE(0x00889730, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Disp911CsPnt>{}>);
NFS_DIAGNOSTIC_CODE(0x00889730, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Disp911CsPnt>{}>);
NFS_BIND_CODE(0x00889740, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Disp911NoDescrip>{}>);
NFS_DIAGNOSTIC_CODE(0x00889740, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Disp911NoDescrip>{}>);
NFS_BIND_CODE(0x00889750, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Unit911Reply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889750, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Unit911Reply>{}>);
NFS_BIND_CODE(0x00889760, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectUTurn>{}>);
NFS_DIAGNOSTIC_CODE(0x00889760, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectUTurn>{}>);
NFS_BIND_CODE(0x00889770, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectOutrun>{}>);
NFS_DIAGNOSTIC_CODE(0x00889770, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectOutrun>{}>);
NFS_BIND_CODE(0x00889780, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostVisual>{}>);
NFS_DIAGNOSTIC_CODE(0x00889780, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostVisual>{}>);
NFS_BIND_CODE(0x00889790, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_RegainVisual>{}>);
NFS_DIAGNOSTIC_CODE(0x00889790, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_RegainVisual>{}>);
NFS_BIND_CODE(0x008897a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect>{}>);
NFS_DIAGNOSTIC_CODE(0x008897a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect>{}>);
NFS_BIND_CODE(0x008897b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispBreakAway>{}>);
NFS_DIAGNOSTIC_CODE(0x008897b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispBreakAway>{}>);
NFS_BIND_CODE(0x008897c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispTimeExpired>{}>);
NFS_DIAGNOSTIC_CODE(0x008897c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispTimeExpired>{}>);
NFS_BIND_CODE(0x008897d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursuitEscalation>{}>);
NFS_DIAGNOSTIC_CODE(0x008897d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursuitEscalation>{}>);
NFS_BIND_CODE(0x008897e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursEscGen>{}>);
NFS_DIAGNOSTIC_CODE(0x008897e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursEscGen>{}>);
NFS_BIND_CODE(0x008897f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_UnitDisabled>{}>);
NFS_DIAGNOSTIC_CODE(0x008897f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_UnitDisabled>{}>);
NFS_BIND_CODE(0x00889800, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CallForEV>{}>);
NFS_DIAGNOSTIC_CODE(0x00889800, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CallForEV>{}>);
NFS_BIND_CODE(0x00889810, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispEVReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889810, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispEVReply>{}>);
NFS_BIND_CODE(0x00889820, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_IntentToRam>{}>);
NFS_DIAGNOSTIC_CODE(0x00889820, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_IntentToRam>{}>);
NFS_BIND_CODE(0x00889830, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>{}>);
NFS_DIAGNOSTIC_CODE(0x00889830, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>{}>);
NFS_BIND_CODE(0x00889840, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_BailoutDeny>{}>);
NFS_DIAGNOSTIC_CODE(0x00889840, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_BailoutDeny>{}>);
NFS_BIND_CODE(0x00889850, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_FocusChange>{}>);
NFS_DIAGNOSTIC_CODE(0x00889850, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_FocusChange>{}>);
NFS_BIND_CODE(0x00889860, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBehaviour>{}>);
NFS_DIAGNOSTIC_CODE(0x00889860, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBehaviour>{}>);
NFS_BIND_CODE(0x00889870, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DriverHistory>{}>);
NFS_DIAGNOSTIC_CODE(0x00889870, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DriverHistory>{}>);
NFS_BIND_CODE(0x00889880, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_OffroadMoment>{}>);
NFS_DIAGNOSTIC_CODE(0x00889880, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_OffroadMoment>{}>);
NFS_BIND_CODE(0x00889890, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Spotted>{}>);
NFS_DIAGNOSTIC_CODE(0x00889890, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Spotted>{}>);
NFS_BIND_CODE(0x008898a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBrake>{}>);
NFS_DIAGNOSTIC_CODE(0x008898a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBrake>{}>);
NFS_BIND_CODE(0x008898b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_WeatherReport>{}>);
NFS_DIAGNOSTIC_CODE(0x008898b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_WeatherReport>{}>);
NFS_BIND_CODE(0x008898c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_HeatJump>{}>);
NFS_DIAGNOSTIC_CODE(0x008898c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_HeatJump>{}>);
NFS_BIND_CODE(0x008898d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DirectionHigh>{}>);
NFS_DIAGNOSTIC_CODE(0x008898d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DirectionHigh>{}>);
NFS_BIND_CODE(0x008898e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispJurisShift>{}>);
NFS_DIAGNOSTIC_CODE(0x008898e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispJurisShift>{}>);
NFS_BIND_CODE(0x008898f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}>);
NFS_DIAGNOSTIC_CODE(0x008898f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}>);
NFS_BIND_CODE(0x00889900, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliLostVisual>{}>);
NFS_DIAGNOSTIC_CODE(0x00889900, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliLostVisual>{}>);
NFS_BIND_CODE(0x00889910, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliIntentToBail>{}>);
NFS_DIAGNOSTIC_CODE(0x00889910, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliIntentToBail>{}>);
NFS_BIND_CODE(0x00889920, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBailout>{}>);
NFS_DIAGNOSTIC_CODE(0x00889920, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBailout>{}>);
NFS_BIND_CODE(0x00889930, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSwarming>{}>);
NFS_DIAGNOSTIC_CODE(0x00889930, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSwarming>{}>);
NFS_BIND_CODE(0x00889940, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSpotter>{}>);
NFS_DIAGNOSTIC_CODE(0x00889940, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSpotter>{}>);
NFS_BIND_CODE(0x00889950, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliHazardAlert>{}>);
NFS_DIAGNOSTIC_CODE(0x00889950, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliHazardAlert>{}>);
NFS_BIND_CODE(0x00889960, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrent>{}>);
NFS_DIAGNOSTIC_CODE(0x00889960, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrent>{}>);
NFS_BIND_CODE(0x00889970, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrentMoving>{}>);
NFS_DIAGNOSTIC_CODE(0x00889970, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrentMoving>{}>);
NFS_BIND_CODE(0x00889980, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBullhornArrest>{}>);
NFS_DIAGNOSTIC_CODE(0x00889980, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBullhornArrest>{}>);
NFS_BIND_CODE(0x00889990, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::E3_Events_E3_Setup>{}>);
NFS_DIAGNOSTIC_CODE(0x00889990, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::E3_Events_E3_Setup>{}>);
NFS_BIND_CODE(0x008899a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}>);
NFS_DIAGNOSTIC_CODE(0x008899a0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}>);
NFS_BIND_CODE(0x008899b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam>{}>);
NFS_DIAGNOSTIC_CODE(0x008899b0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam>{}>);
NFS_BIND_CODE(0x008899c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_RE>{}>);
NFS_DIAGNOSTIC_CODE(0x008899c0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_RE>{}>);
NFS_BIND_CODE(0x008899d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_HO>{}>);
NFS_DIAGNOSTIC_CODE(0x008899d0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_HO>{}>);
NFS_BIND_CODE(0x008899e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_SS>{}>);
NFS_DIAGNOSTIC_CODE(0x008899e0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_SS>{}>);
NFS_BIND_CODE(0x008899f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_TB>{}>);
NFS_DIAGNOSTIC_CODE(0x008899f0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_TB>{}>);
NFS_BIND_CODE(0x00889a00, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRamHigh>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a00, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRamHigh>{}>);
NFS_BIND_CODE(0x00889a10, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_StaticInterrupt>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a10, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_StaticInterrupt>{}>);
NFS_BIND_CODE(0x00889a20, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_RegainVisualInterrupt>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a20, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_RegainVisualInterrupt>{}>);
NFS_BIND_CODE(0x00889a30, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::CellCall>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a30, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::CellCall>{}>);
NFS_BIND_CODE(0x00889a40, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a40, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply>{}>);
NFS_BIND_CODE(0x00889a50, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuperPursuitReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a50, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuperPursuitReply>{}>);
NFS_BIND_CODE(0x00889a60, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReplyFollow>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a60, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReplyFollow>{}>);
NFS_BIND_CODE(0x00889a70, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentForming>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a70, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentForming>{}>);
NFS_BIND_CODE(0x00889a80, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuspectPossiblyGone>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a80, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuspectPossiblyGone>{}>);
NFS_BIND_CODE(0x00889a90, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentMoving>{}>);
NFS_DIAGNOSTIC_CODE(0x00889a90, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentMoving>{}>);
NFS_BIND_CODE(0x00889aa0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_OtherLead>{}>);
NFS_DIAGNOSTIC_CODE(0x00889aa0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_OtherLead>{}>);
NFS_BIND_CODE(0x00889ab0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_PossibleSuspect>{}>);
NFS_DIAGNOSTIC_CODE(0x00889ab0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_PossibleSuspect>{}>);
NFS_BIND_CODE(0x00889ac0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_WrongSuspect>{}>);
NFS_DIAGNOSTIC_CODE(0x00889ac0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_WrongSuspect>{}>);
NFS_BIND_CODE(0x00889ad0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuspectGone>{}>);
NFS_DIAGNOSTIC_CODE(0x00889ad0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuspectGone>{}>);
NFS_BIND_CODE(0x00889ae0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_RBWarning>{}>);
NFS_DIAGNOSTIC_CODE(0x00889ae0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_RBWarning>{}>);
NFS_BIND_CODE(0x00889af0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_RBPosition>{}>);
NFS_DIAGNOSTIC_CODE(0x00889af0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_RBPosition>{}>);
NFS_BIND_CODE(0x00889b00, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_ExtraRBEngage>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b00, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_ExtraRBEngage>{}>);
NFS_BIND_CODE(0x00889b10, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_ExtraRBAverted>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b10, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_ExtraRBAverted>{}>);
NFS_BIND_CODE(0x00889b20, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossBUReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b20, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossBUReply>{}>);
NFS_BIND_CODE(0x00889b30, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossFailReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b30, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossFailReply>{}>);
NFS_BIND_CODE(0x00889b40, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossRBFailReply>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b40, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossRBFailReply>{}>);
NFS_BIND_CODE(0x00889b50, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossPursuitEsc>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b50, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossPursuitEsc>{}>);
NFS_BIND_CODE(0x00889b60, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossSelfStrategy>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b60, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossSelfStrategy>{}>);
NFS_BIND_CODE(0x00889b70, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossMultiStrategy>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b70, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossMultiStrategy>{}>);
NFS_BIND_CODE(0x00889b80, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossBailoutDeny_sub>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b80, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Cross_CrossBailoutDeny_sub>{}>);
NFS_BIND_CODE(0x00889b90, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::D_Day>{}>);
NFS_DIAGNOSTIC_CODE(0x00889b90, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::D_Day>{}>);
NFS_BIND_CODE(0x00889ba0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::DispIntroRace>{}>);
NFS_DIAGNOSTIC_CODE(0x00889ba0, nfs::audio::CsisFunctionHandle::InitializeGlobal<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::DispIntroRace>{}>);
