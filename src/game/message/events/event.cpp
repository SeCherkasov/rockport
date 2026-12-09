#include "game/message/queues/action_queue_registrations.h"
#include "game/lua/bindings/gameplay_message_tables.h"
#include "game/lua/bindings/message_delivery_context.h"
#include "game/lua/bindings/race_event_tables.h"
#include "game/lua/bindings/message_object_publication.h"
#include "game/lua/bindings/simable_event_publication.h"
#include "game/message/events/event_object.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::message {

// Defined in ids.cpp, declared here for the call.
unsigned* MAIEngineRev__GetKind(unsigned* out);
unsigned* MAcceptEnterCareerEvent__GetKind(unsigned* out);
unsigned* MAudioReflection__GetKind(unsigned* out);
unsigned* MBreakerStopCops__GetKind(unsigned* out);
unsigned* MControlPathfinder__GetKind(unsigned* out);
unsigned* MCountdownDone__GetKind(unsigned* out);
unsigned* MDeclineEnterCareerEvent__GetKind(unsigned* out);
unsigned* MEnterFreeRoam__GetKind(unsigned* out);
unsigned* MEnterPostRaceFlow__GetKind(unsigned* out);
unsigned* MEnterRaceOverFlow__GetKind(unsigned* out);
unsigned* MEnterSafeHouse__GetKind(unsigned* out);
unsigned* MEnteringGameplay__GetKind(unsigned* out);
unsigned* MFlowReadyForOutro__GetKind(unsigned* out);
unsigned* MForcePursuitStart__GetKind(unsigned* out);
unsigned* MGamePlayMoment__GetKind(unsigned* out);
unsigned* MICECameraFinished__GetKind(unsigned* out);
unsigned* MJackKnife__GetKind(unsigned* out);
unsigned* MJumpCut__GetKind(unsigned* out);
unsigned* MLoadingComplete__GetKind(unsigned* out);
unsigned* MMiscSound__GetKind(unsigned* out);
unsigned* MNISComplete__GetKind(unsigned* out);
unsigned* MNotifyCellCallComplete__GetKind(unsigned* out);
unsigned* MNotifyCellCallStarted__GetKind(unsigned* out);
unsigned* MNotifyChallengePassed__GetKind(unsigned* out);
unsigned* MNotifyEngineBlown__GetKind(unsigned* out);
unsigned* MNotifyFinished__GetKind(unsigned* out);
unsigned* MNotifyKnockedOut__GetKind(unsigned* out);
unsigned* MNotifyMessageDone__GetKind(unsigned* out);
unsigned* MNotifyMilestoneProgress__GetKind(unsigned* out);
unsigned* MNotifyMilestoneReached__GetKind(unsigned* out);
unsigned* MNotifyMovieFinished__GetKind(unsigned* out);
unsigned* MNotifyMusicFlow__GetKind(unsigned* out);
unsigned* MNotifyOnlineRaceOver__GetKind(unsigned* out);
unsigned* MNotifyPlayerRep__GetKind(unsigned* out);
unsigned* MNotifyPursuitLength__GetKind(unsigned* out);
unsigned* MNotifyRaceAbandoned__GetKind(unsigned* out);
unsigned* MNotifyRacePlacement__GetKind(unsigned* out);
unsigned* MNotifyRaceTime__GetKind(unsigned* out);
unsigned* MNotifyRaceTimeExpired__GetKind(unsigned* out);
unsigned* MNotifyRaceTimeSecTick__GetKind(unsigned* out);
unsigned* MNotifySimTick__GetKind(unsigned* out);
unsigned* MNotifySpeechStatus__GetKind(unsigned* out);
unsigned* MNotifySpeedTrap__GetKind(unsigned* out);
unsigned* MNotifyTimer__GetKind(unsigned* out);
unsigned* MNotifyVehicleDestroyed__GetKind(unsigned* out);
unsigned* MPerpBusted__GetKind(unsigned* out);
unsigned* MPerpEscaped__GetKind(unsigned* out);
unsigned* MPlayerEnterPursuit__GetKind(unsigned* out);
unsigned* MPursuitBreaker__GetKind(unsigned* out);
unsigned* MPursuitOver__GetKind(unsigned* out);
unsigned* MQuitToFrontEnd__GetKind(unsigned* out);
unsigned* MReqBackup__GetKind(unsigned* out);
unsigned* MReqRoadBlock__GetKind(unsigned* out);
unsigned* MRestartRace__GetKind(unsigned* out);
unsigned* MSetCopAutoSpawnMode__GetKind(unsigned* out);
unsigned* MSetCopsEnabled__GetKind(unsigned* out);
unsigned* MSetTrafficSpeed__GetKind(unsigned* out);
unsigned* MSpawnCop__GetKind(unsigned* out);
unsigned* MSpawnTraffic__GetKind(unsigned* out);
unsigned* MStateEnter__GetKind(unsigned* out);
unsigned* MStateExit__GetKind(unsigned* out);
unsigned* MTriggerEnter__GetKind(unsigned* out);
unsigned* MTriggerExit__GetKind(unsigned* out);
unsigned* MTriggerInside__GetKind(unsigned* out);
unsigned* MUnspawnCop__GetKind(unsigned* out);

// Each posting entry supplies its kind, one payload word, and handler identity.
template <class T>
void PostEvent(unsigned argument) {
    unsigned id = 0;
    T::Id(&id);
    if constexpr (requires { T::kHandler; }) {
        EventObject::Post(id, argument, CodeAddress(T::kHandler));
    } else {
        EventObject::Post(id, argument, reinterpret_cast<unsigned>(
            &lua::MessageDeliveryContext::BuildEmptyTable));
    }
}

// 0X0062A790 -> MAIEngineRev__GetKind
struct Event_62a790 {
    static void Id(unsigned* out) { MAIEngineRev__GetKind(out); }
};
template <>
void PostEvent<Event_62a790>(unsigned argument) {
    unsigned id = 0;
    Event_62a790::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::EngineRev));
}
// 0X0062A8D0 -> MAudioReflection__GetKind
struct Event_62a8d0 {
    static void Id(unsigned* out) { MAudioReflection__GetKind(out); }
};
template <>
void PostEvent<Event_62a8d0>(unsigned argument) {
    unsigned id = 0;
    Event_62a8d0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::AudioReflection));
}
// 0X0062AEE0 -> MBreakerStopCops__GetKind
struct Event_62aee0 {
    static void Id(unsigned* out) { MBreakerStopCops__GetKind(out); }
};
template <>
void PostEvent<Event_62aee0>(unsigned argument) {
    unsigned id = 0;
    Event_62aee0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::BreakerStopCops));
}
// 0X0062C220 -> MEnterRaceOverFlow__GetKind
struct Event_62c220 {
    static void Id(unsigned* out) { MEnterRaceOverFlow__GetKind(out); }
};
// 0X0062D1E0 -> MSetTrafficSpeed__GetKind
struct Event_62d1e0 {
    static void Id(unsigned* out) { MSetTrafficSpeed__GetKind(out); }
};
template <>
void PostEvent<Event_62d1e0>(unsigned argument) {
    unsigned id = 0;
    Event_62d1e0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::TrafficSpeed));
}
// 0X0062D7F0 -> MGamePlayMoment__GetKind
struct Event_62d7f0 {
    static void Id(unsigned* out) { MGamePlayMoment__GetKind(out); }
};
template <>
void PostEvent<Event_62d7f0>(unsigned argument) {
    unsigned id = 0;
    Event_62d7f0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::GameplayMoment));
}
// 0X0062F7A0 -> MNotifyMovieFinished__GetKind
struct Event_62f7a0 {
    static void Id(unsigned* out) { MNotifyMovieFinished__GetKind(out); }
};
// 0X00630380 -> MMiscSound__GetKind
struct Event_630380 {
    static constexpr unsigned kHandler = 0x00624730u;
    static void Id(unsigned* out) { MMiscSound__GetKind(out); }
};
// 0X00630770 -> MRestartRace__GetKind
struct Event_630770 {
    static void Id(unsigned* out) { MRestartRace__GetKind(out); }
};
// 0X00630AE0 -> MSetCopAutoSpawnMode__GetKind
struct Event_630ae0 {
    static constexpr unsigned kHandler = 0x00624cc0u;
    static void Id(unsigned* out) { MSetCopAutoSpawnMode__GetKind(out); }
};
// 0X00631320 -> MEnterFreeRoam__GetKind
struct Event_631320 {
    static void Id(unsigned* out) { MEnterFreeRoam__GetKind(out); }
};
// 0X006313A0 -> MFlowReadyForOutro__GetKind
struct Event_6313a0 {
    static void Id(unsigned* out) { MFlowReadyForOutro__GetKind(out); }
};
// 0X00631E00 -> MNotifyMusicFlow__GetKind
struct Event_631e00 {
    static constexpr unsigned kHandler = 0x00625610u;
    static void Id(unsigned* out) { MNotifyMusicFlow__GetKind(out); }
};
// 0X00632420 -> MAcceptEnterCareerEvent__GetKind
struct Event_632420 {
    static void Id(unsigned* out) { MAcceptEnterCareerEvent__GetKind(out); }
};
// 0X006324A0 -> MControlPathfinder__GetKind
struct Event_6324a0 {
    static void Id(unsigned* out) { MControlPathfinder__GetKind(out); }
};
template <>
void PostEvent<Event_6324a0>(unsigned argument) {
    unsigned id = 0;
    Event_6324a0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::ControlPathfinder));
}
// 0X00632520 -> MCountdownDone__GetKind
struct Event_632520 {
    static void Id(unsigned* out) { MCountdownDone__GetKind(out); }
};
// 0X006325A0 -> MDeclineEnterCareerEvent__GetKind
struct Event_6325a0 {
    static void Id(unsigned* out) { MDeclineEnterCareerEvent__GetKind(out); }
};
// 0X00632620 -> MEnteringGameplay__GetKind
struct Event_632620 {
    static void Id(unsigned* out) { MEnteringGameplay__GetKind(out); }
};
// 0X006326A0 -> MEnterPostRaceFlow__GetKind
struct Event_6326a0 {
    static void Id(unsigned* out) { MEnterPostRaceFlow__GetKind(out); }
};
// 0X00632720 -> MEnterSafeHouse__GetKind
struct Event_632720 {
    static void Id(unsigned* out) { MEnterSafeHouse__GetKind(out); }
};
template <>
void PostEvent<Event_632720>(unsigned argument) {
    unsigned id = 0;
    Event_632720::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::EnterSafeHouse));
}
// 0X006327A0 -> MForcePursuitStart__GetKind
struct Event_6327a0 {
    static constexpr unsigned kHandler = 0x00625d60u;
    static void Id(unsigned* out) { MForcePursuitStart__GetKind(out); }
};
// 0X00632820 -> MICECameraFinished__GetKind
struct Event_632820 {
    static void Id(unsigned* out) { MICECameraFinished__GetKind(out); }
};
// 0X006328A0 -> MJackKnife__GetKind
struct Event_6328a0 {
    static void Id(unsigned* out) { MJackKnife__GetKind(out); }
};
// 0X00632920 -> MJumpCut__GetKind
struct Event_632920 {
    static constexpr unsigned kHandler = 0x00625dc0u;
    static void Id(unsigned* out) { MJumpCut__GetKind(out); }
};
// 0X006329A0 -> MLoadingComplete__GetKind
struct Event_6329a0 {
    static void Id(unsigned* out) { MLoadingComplete__GetKind(out); }
};
// 0X00632A20 -> MNISComplete__GetKind
struct Event_632a20 {
    static void Id(unsigned* out) { MNISComplete__GetKind(out); }
};
template <>
void PostEvent<Event_632a20>(unsigned argument) {
    unsigned id = 0;
    Event_632a20::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::NISComplete));
}
// 0X00632AA0 -> MNotifyCellCallComplete__GetKind
struct Event_632aa0 {
    static void Id(unsigned* out) { MNotifyCellCallComplete__GetKind(out); }
};
// 0X00632B20 -> MNotifyCellCallStarted__GetKind
struct Event_632b20 {
    static void Id(unsigned* out) { MNotifyCellCallStarted__GetKind(out); }
};
// 0X00632BA0 -> MNotifyChallengePassed__GetKind
struct Event_632ba0 {
    static void Id(unsigned* out) { MNotifyChallengePassed__GetKind(out); }
};
template <>
void PostEvent<Event_632ba0>(unsigned argument) {
    unsigned id = 0;
    Event_632ba0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::ChallengePassed));
}
// 0X00632C20 -> MNotifyFinished__GetKind
struct Event_632c20 {
    static void Id(unsigned* out) { MNotifyFinished__GetKind(out); }
};
template <>
void PostEvent<Event_632c20>(unsigned argument) {
    unsigned id = 0;
    Event_632c20::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::Finished));
}
// 0X00632CA0 -> MNotifyMessageDone__GetKind
struct Event_632ca0 {
    static void Id(unsigned* out) { MNotifyMessageDone__GetKind(out); }
};
// 0X00632D20 -> MNotifyMilestoneProgress__GetKind
struct Event_632d20 {
    static void Id(unsigned* out) { MNotifyMilestoneProgress__GetKind(out); }
};
template <>
void PostEvent<Event_632d20>(unsigned argument) {
    unsigned id = 0;
    Event_632d20::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::MilestoneProgress));
}
// 0X00632DA0 -> MNotifyMilestoneReached__GetKind
struct Event_632da0 {
    static void Id(unsigned* out) { MNotifyMilestoneReached__GetKind(out); }
};
template <>
void PostEvent<Event_632da0>(unsigned argument) {
    unsigned id = 0;
    Event_632da0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::MilestoneReached));
}
// 0X00632E20 -> MNotifyOnlineRaceOver__GetKind
struct Event_632e20 {
    static constexpr unsigned kHandler = 0x00626160u;
    static void Id(unsigned* out) { MNotifyOnlineRaceOver__GetKind(out); }
};
// 0X00632EA0 -> MNotifyRaceAbandoned__GetKind
struct Event_632ea0 {
    static void Id(unsigned* out) { MNotifyRaceAbandoned__GetKind(out); }
};
// 0X00632F20 -> MNotifyRaceTime__GetKind
struct Event_632f20 {
    static void Id(unsigned* out) { MNotifyRaceTime__GetKind(out); }
};
template <>
void PostEvent<Event_632f20>(unsigned argument) {
    unsigned id = 0;
    Event_632f20::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::RaceTime));
}
// 0X00632FA0 -> MNotifyRaceTimeExpired__GetKind
struct Event_632fa0 {
    static void Id(unsigned* out) { MNotifyRaceTimeExpired__GetKind(out); }
};
// 0X00633020 -> MNotifyRaceTimeSecTick__GetKind
struct Event_633020 {
    static constexpr unsigned kHandler = 0x00626240u;
    static void Id(unsigned* out) { MNotifyRaceTimeSecTick__GetKind(out); }
};
// 0X006330A0 -> MNotifySimTick__GetKind
struct Event_6330a0 {
    static void Id(unsigned* out) { MNotifySimTick__GetKind(out); }
};
template <>
void PostEvent<Event_6330a0>(unsigned argument) {
    unsigned id = 0;
    Event_6330a0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::SimTick));
}
// 0X00633120 -> MNotifySpeechStatus__GetKind
struct Event_633120 {
    static void Id(unsigned* out) { MNotifySpeechStatus__GetKind(out); }
};
template <>
void PostEvent<Event_633120>(unsigned argument) {
    unsigned id = 0;
    Event_633120::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::SpeechStatus));
}
// 0X006331A0 -> MNotifyTimer__GetKind
struct Event_6331a0 {
    static void Id(unsigned* out) { MNotifyTimer__GetKind(out); }
};
template <>
void PostEvent<Event_6331a0>(unsigned argument) {
    unsigned id = 0;
    Event_6331a0::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::Timer));
}
// 0X00633220 -> MPlayerEnterPursuit__GetKind
struct Event_633220 {
    static void Id(unsigned* out) { MPlayerEnterPursuit__GetKind(out); }
};
// 0X006332A0 -> MPursuitBreaker__GetKind
struct Event_6332a0 {
    static constexpr unsigned kHandler = 0x00626510u;
    static void Id(unsigned* out) { MPursuitBreaker__GetKind(out); }
};
// 0X00633320 -> MQuitToFrontEnd__GetKind
struct Event_633320 {
    static void Id(unsigned* out) { MQuitToFrontEnd__GetKind(out); }
};
// 0X006333A0 -> MReqBackup__GetKind
struct Event_6333a0 {
    static constexpr unsigned kHandler = 0x00626660u;
    static void Id(unsigned* out) { MReqBackup__GetKind(out); }
};
// 0X00633420 -> MReqRoadBlock__GetKind
struct Event_633420 {
    static constexpr unsigned kHandler = 0x006266a0u;
    static void Id(unsigned* out) { MReqRoadBlock__GetKind(out); }
};
// 0X006334A0 -> MSetCopsEnabled__GetKind
struct Event_6334a0 {
    static constexpr unsigned kHandler = 0x006266e0u;
    static void Id(unsigned* out) { MSetCopsEnabled__GetKind(out); }
};
// 0X00633520 -> MSpawnCop__GetKind
struct Event_633520 {
    static void Id(unsigned* out) { MSpawnCop__GetKind(out); }
};
template <>
void PostEvent<Event_633520>(unsigned argument) {
    unsigned id = 0;
    Event_633520::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::GameplayMessageTables::SpawnCop));
}
// 0X006335A0 -> MSpawnTraffic__GetKind
struct Event_6335a0 {
    static constexpr unsigned kHandler = 0x006268d0u;
    static void Id(unsigned* out) { MSpawnTraffic__GetKind(out); }
};
// 0X00633620 -> MStateEnter__GetKind
struct Event_633620 {
    static void Id(unsigned* out) { MStateEnter__GetKind(out); }
};
// 0X006336A0 -> MStateExit__GetKind
struct Event_6336a0 {
    static void Id(unsigned* out) { MStateExit__GetKind(out); }
};
// 0X00640720 -> MNotifyEngineBlown__GetKind
struct Event_640720 {
    static void Id(unsigned* out) { MNotifyEngineBlown__GetKind(out); }
};
template <>
void PostEvent<Event_640720>(unsigned argument) {
    unsigned id = 0;
    Event_640720::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::SimableEventPublication::Racer));
}
// 0X00642580 -> MNotifyVehicleDestroyed__GetKind
struct Event_642580 {
    static void Id(unsigned* out) { MNotifyVehicleDestroyed__GetKind(out); }
};
template <>
void PostEvent<Event_642580>(unsigned argument) {
    unsigned id = 0;
    Event_642580::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::SimableEventPublication::Racer));
}
// 0X00642690 -> MNotifyKnockedOut__GetKind
struct Event_642690 {
    static void Id(unsigned* out) { MNotifyKnockedOut__GetKind(out); }
};
template <>
void PostEvent<Event_642690>(unsigned argument) {
    unsigned id = 0;
    Event_642690::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::SimableEventPublication::Racer));
}
// 0X00642710 -> MNotifyPlayerRep__GetKind
struct Event_642710 {
    static void Id(unsigned* out) { MNotifyPlayerRep__GetKind(out); }
};

template <>
void PostEvent<Event_642710>(unsigned argument) {
    unsigned id = 0;
    Event_642710::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::RaceEventTables::Racer));
}
// 0X00642790 -> MNotifyPursuitLength__GetKind
struct Event_642790 {
    static void Id(unsigned* out) { MNotifyPursuitLength__GetKind(out); }
};

template <>
void PostEvent<Event_642790>(unsigned argument) {
    unsigned id = 0;
    Event_642790::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::RaceEventTables::Pursuit));
}
// 0X00642810 -> MNotifyRacePlacement__GetKind
struct Event_642810 {
    static constexpr unsigned kHandler = 0x0063c4a0u;
    static void Id(unsigned* out) { MNotifyRacePlacement__GetKind(out); }
};
// 0X00642890 -> MNotifySpeedTrap__GetKind
struct Event_642890 {
    static constexpr unsigned kHandler = 0x0063c590u;
    static void Id(unsigned* out) { MNotifySpeedTrap__GetKind(out); }
};
// 0X00642910 -> MPerpBusted__GetKind
struct Event_642910 {
    static void Id(unsigned* out) { MPerpBusted__GetKind(out); }
};
template <>
void PostEvent<Event_642910>(unsigned argument) {
    unsigned id = 0;
    Event_642910::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::SimableEventPublication::Perpetrator));
}
// 0X00642990 -> MPerpEscaped__GetKind
struct Event_642990 {
    static void Id(unsigned* out) { MPerpEscaped__GetKind(out); }
};
template <>
void PostEvent<Event_642990>(unsigned argument) {
    unsigned id = 0;
    Event_642990::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::SimableEventPublication::Perpetrator));
}
// 0X00642A10 -> MPursuitOver__GetKind
struct Event_642a10 {
    static void Id(unsigned* out) { MPursuitOver__GetKind(out); }
};
template <>
void PostEvent<Event_642a10>(unsigned argument) {
    unsigned id = 0;
    Event_642a10::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::SimableEventPublication::Perpetrator));
}
// 0X00642A90 -> MTriggerEnter__GetKind
struct Event_642a90 {
    static void Id(unsigned* out) { MTriggerEnter__GetKind(out); }
};

template <>
void PostEvent<Event_642a90>(unsigned argument) {
    unsigned id = 0;
    Event_642a90::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::MessageObjectPublication::Publish));
}
// 0X00642B10 -> MTriggerExit__GetKind
struct Event_642b10 {
    static void Id(unsigned* out) { MTriggerExit__GetKind(out); }
};

template <>
void PostEvent<Event_642b10>(unsigned argument) {
    unsigned id = 0;
    Event_642b10::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::MessageObjectPublication::Publish));
}
// 0X00642B90 -> MTriggerInside__GetKind
struct Event_642b90 {
    static void Id(unsigned* out) { MTriggerInside__GetKind(out); }
};

template <>
void PostEvent<Event_642b90>(unsigned argument) {
    unsigned id = 0;
    Event_642b90::Id(&id);
    EventObject::Post(id, argument, reinterpret_cast<unsigned>(
        &lua::MessageObjectPublication::Publish));
}
// 0X00642C10 -> MUnspawnCop__GetKind
struct Event_642c10 {
    static constexpr unsigned kHandler = 0x0063cad0u;
    static void Id(unsigned* out) { MUnspawnCop__GetKind(out); }
};

// Post1 bodies and their explicit instantiations live in queues/send.cpp.
template <class T> unsigned Post1(unsigned payload, unsigned target, unsigned sender);
#define NFS_ACTION_QUEUE_REGISTRATION(subscribe, post) struct Post1_##subscribe;
#include "game/message/queues/action_queue_registration_rows.inc"
#undef NFS_ACTION_QUEUE_REGISTRATION

constinit const std::array<ActionQueueRegistration, kActionQueueRegistrationCount>
    kActionQueueRegistrations = std::array{
#define NFS_ACTION_QUEUE_REGISTRATION(subscribe, post) \
        ActionQueueRegistration{&Post1<Post1_##subscribe>, &PostEvent<Event_##post>},
#include "game/message/queues/action_queue_registration_rows.inc"
#undef NFS_ACTION_QUEUE_REGISTRATION
    };

}  // namespace nfs::message

NFS_BIND_CODE(0x0062a790, nfs::message::PostEvent<nfs::message::Event_62a790>);
NFS_DIAGNOSTIC_CODE(0x0062a790, nfs::message::PostEvent<nfs::message::Event_62a790>);
NFS_BIND_CODE(0x0062a8d0, nfs::message::PostEvent<nfs::message::Event_62a8d0>);
NFS_DIAGNOSTIC_CODE(0x0062a8d0, nfs::message::PostEvent<nfs::message::Event_62a8d0>);
NFS_BIND_CODE(0x0062aee0, nfs::message::PostEvent<nfs::message::Event_62aee0>);
NFS_DIAGNOSTIC_CODE(0x0062aee0, nfs::message::PostEvent<nfs::message::Event_62aee0>);
NFS_BIND_CODE(0x0062c220, nfs::message::PostEvent<nfs::message::Event_62c220>);
NFS_DIAGNOSTIC_CODE(0x0062c220, nfs::message::PostEvent<nfs::message::Event_62c220>);
NFS_BIND_CODE(0x0062d1e0, nfs::message::PostEvent<nfs::message::Event_62d1e0>);
NFS_DIAGNOSTIC_CODE(0x0062d1e0, nfs::message::PostEvent<nfs::message::Event_62d1e0>);
NFS_BIND_CODE(0x0062d7f0, nfs::message::PostEvent<nfs::message::Event_62d7f0>);
NFS_DIAGNOSTIC_CODE(0x0062d7f0, nfs::message::PostEvent<nfs::message::Event_62d7f0>);
NFS_BIND_CODE(0x0062f7a0, nfs::message::PostEvent<nfs::message::Event_62f7a0>);
NFS_DIAGNOSTIC_CODE(0x0062f7a0, nfs::message::PostEvent<nfs::message::Event_62f7a0>);
NFS_BIND_CODE(0x00630380, nfs::message::PostEvent<nfs::message::Event_630380>);
NFS_DIAGNOSTIC_CODE(0x00630380, nfs::message::PostEvent<nfs::message::Event_630380>);
NFS_BIND_CODE(0x00630770, nfs::message::PostEvent<nfs::message::Event_630770>);
NFS_DIAGNOSTIC_CODE(0x00630770, nfs::message::PostEvent<nfs::message::Event_630770>);
NFS_BIND_CODE(0x00630ae0, nfs::message::PostEvent<nfs::message::Event_630ae0>);
NFS_DIAGNOSTIC_CODE(0x00630ae0, nfs::message::PostEvent<nfs::message::Event_630ae0>);
NFS_BIND_CODE(0x00631320, nfs::message::PostEvent<nfs::message::Event_631320>);
NFS_DIAGNOSTIC_CODE(0x00631320, nfs::message::PostEvent<nfs::message::Event_631320>);
NFS_BIND_CODE(0x006313a0, nfs::message::PostEvent<nfs::message::Event_6313a0>);
NFS_DIAGNOSTIC_CODE(0x006313a0, nfs::message::PostEvent<nfs::message::Event_6313a0>);
NFS_BIND_CODE(0x00631e00, nfs::message::PostEvent<nfs::message::Event_631e00>);
NFS_DIAGNOSTIC_CODE(0x00631e00, nfs::message::PostEvent<nfs::message::Event_631e00>);
NFS_BIND_CODE(0x00632420, nfs::message::PostEvent<nfs::message::Event_632420>);
NFS_DIAGNOSTIC_CODE(0x00632420, nfs::message::PostEvent<nfs::message::Event_632420>);
NFS_BIND_CODE(0x006324a0, nfs::message::PostEvent<nfs::message::Event_6324a0>);
NFS_DIAGNOSTIC_CODE(0x006324a0, nfs::message::PostEvent<nfs::message::Event_6324a0>);
NFS_BIND_CODE(0x00632520, nfs::message::PostEvent<nfs::message::Event_632520>);
NFS_DIAGNOSTIC_CODE(0x00632520, nfs::message::PostEvent<nfs::message::Event_632520>);
NFS_BIND_CODE(0x006325a0, nfs::message::PostEvent<nfs::message::Event_6325a0>);
NFS_DIAGNOSTIC_CODE(0x006325a0, nfs::message::PostEvent<nfs::message::Event_6325a0>);
NFS_BIND_CODE(0x00632620, nfs::message::PostEvent<nfs::message::Event_632620>);
NFS_DIAGNOSTIC_CODE(0x00632620, nfs::message::PostEvent<nfs::message::Event_632620>);
NFS_BIND_CODE(0x006326a0, nfs::message::PostEvent<nfs::message::Event_6326a0>);
NFS_DIAGNOSTIC_CODE(0x006326a0, nfs::message::PostEvent<nfs::message::Event_6326a0>);
NFS_BIND_CODE(0x00632720, nfs::message::PostEvent<nfs::message::Event_632720>);
NFS_DIAGNOSTIC_CODE(0x00632720, nfs::message::PostEvent<nfs::message::Event_632720>);
NFS_BIND_CODE(0x006327a0, nfs::message::PostEvent<nfs::message::Event_6327a0>);
NFS_DIAGNOSTIC_CODE(0x006327a0, nfs::message::PostEvent<nfs::message::Event_6327a0>);
NFS_BIND_CODE(0x00632820, nfs::message::PostEvent<nfs::message::Event_632820>);
NFS_DIAGNOSTIC_CODE(0x00632820, nfs::message::PostEvent<nfs::message::Event_632820>);
NFS_BIND_CODE(0x006328a0, nfs::message::PostEvent<nfs::message::Event_6328a0>);
NFS_DIAGNOSTIC_CODE(0x006328a0, nfs::message::PostEvent<nfs::message::Event_6328a0>);
NFS_BIND_CODE(0x00632920, nfs::message::PostEvent<nfs::message::Event_632920>);
NFS_DIAGNOSTIC_CODE(0x00632920, nfs::message::PostEvent<nfs::message::Event_632920>);
NFS_BIND_CODE(0x006329a0, nfs::message::PostEvent<nfs::message::Event_6329a0>);
NFS_DIAGNOSTIC_CODE(0x006329a0, nfs::message::PostEvent<nfs::message::Event_6329a0>);
NFS_BIND_CODE(0x00632a20, nfs::message::PostEvent<nfs::message::Event_632a20>);
NFS_DIAGNOSTIC_CODE(0x00632a20, nfs::message::PostEvent<nfs::message::Event_632a20>);
NFS_BIND_CODE(0x00632aa0, nfs::message::PostEvent<nfs::message::Event_632aa0>);
NFS_DIAGNOSTIC_CODE(0x00632aa0, nfs::message::PostEvent<nfs::message::Event_632aa0>);
NFS_BIND_CODE(0x00632b20, nfs::message::PostEvent<nfs::message::Event_632b20>);
NFS_DIAGNOSTIC_CODE(0x00632b20, nfs::message::PostEvent<nfs::message::Event_632b20>);
NFS_BIND_CODE(0x00632ba0, nfs::message::PostEvent<nfs::message::Event_632ba0>);
NFS_DIAGNOSTIC_CODE(0x00632ba0, nfs::message::PostEvent<nfs::message::Event_632ba0>);
NFS_BIND_CODE(0x00632c20, nfs::message::PostEvent<nfs::message::Event_632c20>);
NFS_DIAGNOSTIC_CODE(0x00632c20, nfs::message::PostEvent<nfs::message::Event_632c20>);
NFS_BIND_CODE(0x00632ca0, nfs::message::PostEvent<nfs::message::Event_632ca0>);
NFS_DIAGNOSTIC_CODE(0x00632ca0, nfs::message::PostEvent<nfs::message::Event_632ca0>);
NFS_BIND_CODE(0x00632d20, nfs::message::PostEvent<nfs::message::Event_632d20>);
NFS_DIAGNOSTIC_CODE(0x00632d20, nfs::message::PostEvent<nfs::message::Event_632d20>);
NFS_BIND_CODE(0x00632da0, nfs::message::PostEvent<nfs::message::Event_632da0>);
NFS_DIAGNOSTIC_CODE(0x00632da0, nfs::message::PostEvent<nfs::message::Event_632da0>);
NFS_BIND_CODE(0x00632e20, nfs::message::PostEvent<nfs::message::Event_632e20>);
NFS_DIAGNOSTIC_CODE(0x00632e20, nfs::message::PostEvent<nfs::message::Event_632e20>);
NFS_BIND_CODE(0x00632ea0, nfs::message::PostEvent<nfs::message::Event_632ea0>);
NFS_DIAGNOSTIC_CODE(0x00632ea0, nfs::message::PostEvent<nfs::message::Event_632ea0>);
NFS_BIND_CODE(0x00632f20, nfs::message::PostEvent<nfs::message::Event_632f20>);
NFS_DIAGNOSTIC_CODE(0x00632f20, nfs::message::PostEvent<nfs::message::Event_632f20>);
NFS_BIND_CODE(0x00632fa0, nfs::message::PostEvent<nfs::message::Event_632fa0>);
NFS_DIAGNOSTIC_CODE(0x00632fa0, nfs::message::PostEvent<nfs::message::Event_632fa0>);
NFS_BIND_CODE(0x00633020, nfs::message::PostEvent<nfs::message::Event_633020>);
NFS_DIAGNOSTIC_CODE(0x00633020, nfs::message::PostEvent<nfs::message::Event_633020>);
NFS_BIND_CODE(0x006330a0, nfs::message::PostEvent<nfs::message::Event_6330a0>);
NFS_DIAGNOSTIC_CODE(0x006330a0, nfs::message::PostEvent<nfs::message::Event_6330a0>);
NFS_BIND_CODE(0x00633120, nfs::message::PostEvent<nfs::message::Event_633120>);
NFS_DIAGNOSTIC_CODE(0x00633120, nfs::message::PostEvent<nfs::message::Event_633120>);
NFS_BIND_CODE(0x006331a0, nfs::message::PostEvent<nfs::message::Event_6331a0>);
NFS_DIAGNOSTIC_CODE(0x006331a0, nfs::message::PostEvent<nfs::message::Event_6331a0>);
NFS_BIND_CODE(0x00633220, nfs::message::PostEvent<nfs::message::Event_633220>);
NFS_DIAGNOSTIC_CODE(0x00633220, nfs::message::PostEvent<nfs::message::Event_633220>);
NFS_BIND_CODE(0x006332a0, nfs::message::PostEvent<nfs::message::Event_6332a0>);
NFS_DIAGNOSTIC_CODE(0x006332a0, nfs::message::PostEvent<nfs::message::Event_6332a0>);
NFS_BIND_CODE(0x00633320, nfs::message::PostEvent<nfs::message::Event_633320>);
NFS_DIAGNOSTIC_CODE(0x00633320, nfs::message::PostEvent<nfs::message::Event_633320>);
NFS_BIND_CODE(0x006333a0, nfs::message::PostEvent<nfs::message::Event_6333a0>);
NFS_DIAGNOSTIC_CODE(0x006333a0, nfs::message::PostEvent<nfs::message::Event_6333a0>);
NFS_BIND_CODE(0x00633420, nfs::message::PostEvent<nfs::message::Event_633420>);
NFS_DIAGNOSTIC_CODE(0x00633420, nfs::message::PostEvent<nfs::message::Event_633420>);
NFS_BIND_CODE(0x006334a0, nfs::message::PostEvent<nfs::message::Event_6334a0>);
NFS_DIAGNOSTIC_CODE(0x006334a0, nfs::message::PostEvent<nfs::message::Event_6334a0>);
NFS_BIND_CODE(0x00633520, nfs::message::PostEvent<nfs::message::Event_633520>);
NFS_DIAGNOSTIC_CODE(0x00633520, nfs::message::PostEvent<nfs::message::Event_633520>);
NFS_BIND_CODE(0x006335a0, nfs::message::PostEvent<nfs::message::Event_6335a0>);
NFS_DIAGNOSTIC_CODE(0x006335a0, nfs::message::PostEvent<nfs::message::Event_6335a0>);
NFS_BIND_CODE(0x00633620, nfs::message::PostEvent<nfs::message::Event_633620>);
NFS_DIAGNOSTIC_CODE(0x00633620, nfs::message::PostEvent<nfs::message::Event_633620>);
NFS_BIND_CODE(0x006336a0, nfs::message::PostEvent<nfs::message::Event_6336a0>);
NFS_DIAGNOSTIC_CODE(0x006336a0, nfs::message::PostEvent<nfs::message::Event_6336a0>);
NFS_BIND_CODE(0x00640720, nfs::message::PostEvent<nfs::message::Event_640720>);
NFS_DIAGNOSTIC_CODE(0x00640720, nfs::message::PostEvent<nfs::message::Event_640720>);
NFS_BIND_CODE(0x00642580, nfs::message::PostEvent<nfs::message::Event_642580>);
NFS_DIAGNOSTIC_CODE(0x00642580, nfs::message::PostEvent<nfs::message::Event_642580>);
NFS_BIND_CODE(0x00642690, nfs::message::PostEvent<nfs::message::Event_642690>);
NFS_DIAGNOSTIC_CODE(0x00642690, nfs::message::PostEvent<nfs::message::Event_642690>);
NFS_BIND_CODE(0x00642710, nfs::message::PostEvent<nfs::message::Event_642710>);
NFS_DIAGNOSTIC_CODE(0x00642710, nfs::message::PostEvent<nfs::message::Event_642710>);
NFS_BIND_CODE(0x00642790, nfs::message::PostEvent<nfs::message::Event_642790>);
NFS_DIAGNOSTIC_CODE(0x00642790, nfs::message::PostEvent<nfs::message::Event_642790>);
NFS_BIND_CODE(0x00642810, nfs::message::PostEvent<nfs::message::Event_642810>);
NFS_DIAGNOSTIC_CODE(0x00642810, nfs::message::PostEvent<nfs::message::Event_642810>);
NFS_BIND_CODE(0x00642890, nfs::message::PostEvent<nfs::message::Event_642890>);
NFS_DIAGNOSTIC_CODE(0x00642890, nfs::message::PostEvent<nfs::message::Event_642890>);
NFS_BIND_CODE(0x00642910, nfs::message::PostEvent<nfs::message::Event_642910>);
NFS_DIAGNOSTIC_CODE(0x00642910, nfs::message::PostEvent<nfs::message::Event_642910>);
NFS_BIND_CODE(0x00642990, nfs::message::PostEvent<nfs::message::Event_642990>);
NFS_DIAGNOSTIC_CODE(0x00642990, nfs::message::PostEvent<nfs::message::Event_642990>);
NFS_BIND_CODE(0x00642a10, nfs::message::PostEvent<nfs::message::Event_642a10>);
NFS_DIAGNOSTIC_CODE(0x00642a10, nfs::message::PostEvent<nfs::message::Event_642a10>);
NFS_BIND_CODE(0x00642a90, nfs::message::PostEvent<nfs::message::Event_642a90>);
NFS_DIAGNOSTIC_CODE(0x00642a90, nfs::message::PostEvent<nfs::message::Event_642a90>);
NFS_BIND_CODE(0x00642b10, nfs::message::PostEvent<nfs::message::Event_642b10>);
NFS_DIAGNOSTIC_CODE(0x00642b10, nfs::message::PostEvent<nfs::message::Event_642b10>);
NFS_BIND_CODE(0x00642b90, nfs::message::PostEvent<nfs::message::Event_642b90>);
NFS_DIAGNOSTIC_CODE(0x00642b90, nfs::message::PostEvent<nfs::message::Event_642b90>);
NFS_BIND_CODE(0x00642c10, nfs::message::PostEvent<nfs::message::Event_642c10>);
NFS_DIAGNOSTIC_CODE(0x00642c10, nfs::message::PostEvent<nfs::message::Event_642c10>);
