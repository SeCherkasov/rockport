#include "core/original_data/copy.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/observers/observer_registration.h"
#include "game/message/observers/observer_list.h"
#include "game/message/queues/audio_subscriptions.h"
#include "core/original_data/shared/objects.h"

// These ABI entries build subscription callbacks for generated message kinds.
// Payload ordering and the globally assigned handler identifier are shared by
// all three families; Subscribe owns indexing and listener registration.

namespace nfs::message {
namespace {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_DATA(0x008F831C)
constinit unsigned messageSequence = 1;
#endif

unsigned NextMessageSequence() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageSequence++;
#else
    return (*reinterpret_cast<unsigned*>(0x008f831cu))++;
#endif
}
}  // namespace

// The name hashes these post, declared for the call rather than defined here.
// The definitions and the strings they hash are in ids.cpp.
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

// One word of payload.
template <class T>
unsigned Post1(unsigned payload, unsigned target, unsigned sender) {
    Subscription message = {};
    message.payload[0] = payload;
    message.callback = &Subscription::InvokeSingleWordDelegate;

    unsigned scratch = 0;
    message.eventId = *T::Id(&scratch);
    message.handler = NextMessageSequence();
    message.eventKind = sender;

    return Subscribe(message, target);
}

// Two words, and the second of them lands first.
template <class T>
unsigned Post2(unsigned second, unsigned first, unsigned target, unsigned sender) {
    Subscription message = {};
    message.payload[0] = first;
    message.payload[1] = second;
    message.callback = &Subscription::InvokeBoundDelegate;

    unsigned scratch = 0;
    message.eventId = *T::Id(&scratch);
    message.handler = NextMessageSequence();
    message.eventKind = sender;

    return Subscribe(message, target);
}

// Three words, and the one that arrives first lands last.
template <class T>
unsigned Post3(unsigned third, unsigned first, unsigned second,
               unsigned target, unsigned sender) {
    Subscription message = {};
    message.payload[2] = third;
    message.payload[0] = first;
    message.payload[1] = second;
    message.callback = &Subscription::InvokeAdjustedDelegate;

    unsigned scratch = 0;
    message.eventId = *T::Id(&scratch);
    message.handler = NextMessageSequence();
    message.eventKind = sender;

    return Subscribe(message, target);
}

// 0x006356A0 -> MEnterFreeRoam__GetKind
struct Post1_6356a0 {
    static unsigned* Id(unsigned* out) {
        return MEnterFreeRoam__GetKind(out);
    }
};
// 0x00635720 -> MNotifyRaceTimeSecTick__GetKind
struct Post1_635720 {
    static unsigned* Id(unsigned* out) {
        return MNotifyRaceTimeSecTick__GetKind(out);
    }
};
// 0x006357A0 -> MNotifyMilestoneProgress__GetKind
struct Post1_6357a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyMilestoneProgress__GetKind(out);
    }
};
// 0x00635820 -> MNotifyPlayerRep__GetKind
struct Post1_635820 {
    static unsigned* Id(unsigned* out) {
        return MNotifyPlayerRep__GetKind(out);
    }
};
// 0x006358A0 -> MNotifyMilestoneReached__GetKind
struct Post1_6358a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyMilestoneReached__GetKind(out);
    }
};
// 0x00635920 -> MTriggerExit__GetKind
struct Post1_635920 {
    static unsigned* Id(unsigned* out) {
        return MTriggerExit__GetKind(out);
    }
};
// 0x006359A0 -> MICECameraFinished__GetKind
struct Post1_6359a0 {
    static unsigned* Id(unsigned* out) {
        return MICECameraFinished__GetKind(out);
    }
};
// 0x00635A20 -> MNotifyCellCallComplete__GetKind
struct Post1_635a20 {
    static unsigned* Id(unsigned* out) {
        return MNotifyCellCallComplete__GetKind(out);
    }
};
// 0x00635AA0 -> MEnteringGameplay__GetKind
struct Post1_635aa0 {
    static unsigned* Id(unsigned* out) {
        return MEnteringGameplay__GetKind(out);
    }
};
// 0x00635B20 -> MNotifyEngineBlown__GetKind
struct Post1_635b20 {
    static unsigned* Id(unsigned* out) {
        return MNotifyEngineBlown__GetKind(out);
    }
};
// 0x00635BA0 -> MJackKnife__GetKind
struct Post1_635ba0 {
    static unsigned* Id(unsigned* out) {
        return MJackKnife__GetKind(out);
    }
};
// 0x00635C20 -> MNotifyMusicFlow__GetKind
struct Post1_635c20 {
    static unsigned* Id(unsigned* out) {
        return MNotifyMusicFlow__GetKind(out);
    }
};
// 0x00635CA0 -> MTriggerInside__GetKind
struct Post1_635ca0 {
    static unsigned* Id(unsigned* out) {
        return MTriggerInside__GetKind(out);
    }
};
// 0x00635D20 -> MPerpBusted__GetKind
struct Post1_635d20 {
    static unsigned* Id(unsigned* out) {
        return MPerpBusted__GetKind(out);
    }
};
// 0x00635DA0 -> MUnspawnCop__GetKind
struct Post1_635da0 {
    static unsigned* Id(unsigned* out) {
        return MUnspawnCop__GetKind(out);
    }
};
// 0x00635E20 -> MNotifyFinished__GetKind
struct Post1_635e20 {
    static unsigned* Id(unsigned* out) {
        return MNotifyFinished__GetKind(out);
    }
};
// 0x00635EA0 -> MNotifyChallengePassed__GetKind
struct Post1_635ea0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyChallengePassed__GetKind(out);
    }
};
// 0x00635F20 -> MAudioReflection__GetKind
struct Post1_635f20 {
    static unsigned* Id(unsigned* out) {
        return MAudioReflection__GetKind(out);
    }
};
// 0x00635FA0 -> MJumpCut__GetKind
struct Post1_635fa0 {
    static unsigned* Id(unsigned* out) {
        return MJumpCut__GetKind(out);
    }
};
// 0x00636020 -> MFlowReadyForOutro__GetKind
struct Post1_636020 {
    static unsigned* Id(unsigned* out) {
        return MFlowReadyForOutro__GetKind(out);
    }
};
// 0x006360A0 -> MNotifyCellCallStarted__GetKind
struct Post1_6360a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyCellCallStarted__GetKind(out);
    }
};
// 0x00636120 -> MNISComplete__GetKind
struct Post1_636120 {
    static unsigned* Id(unsigned* out) {
        return MNISComplete__GetKind(out);
    }
};
// 0x006361A0 -> MQuitToFrontEnd__GetKind
struct Post1_6361a0 {
    static unsigned* Id(unsigned* out) {
        return MQuitToFrontEnd__GetKind(out);
    }
};
// 0x00636220 -> MNotifyMovieFinished__GetKind
struct Post1_636220 {
    static unsigned* Id(unsigned* out) {
        return MNotifyMovieFinished__GetKind(out);
    }
};
// 0x006362A0 -> MNotifyRaceTime__GetKind
struct Post1_6362a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyRaceTime__GetKind(out);
    }
};
// 0x00636320 -> MAcceptEnterCareerEvent__GetKind
struct Post1_636320 {
    static unsigned* Id(unsigned* out) {
        return MAcceptEnterCareerEvent__GetKind(out);
    }
};
// 0x006363A0 -> MNotifyRaceAbandoned__GetKind
struct Post1_6363a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyRaceAbandoned__GetKind(out);
    }
};
// 0x00636420 -> MSetCopsEnabled__GetKind
struct Post1_636420 {
    static unsigned* Id(unsigned* out) {
        return MSetCopsEnabled__GetKind(out);
    }
};
// 0x006364A0 -> MEnterSafeHouse__GetKind
struct Post1_6364a0 {
    static unsigned* Id(unsigned* out) {
        return MEnterSafeHouse__GetKind(out);
    }
};
// 0x00636520 -> MEnterRaceOverFlow__GetKind
struct Post1_636520 {
    static unsigned* Id(unsigned* out) {
        return MEnterRaceOverFlow__GetKind(out);
    }
};
// 0x006365A0 -> MAIEngineRev__GetKind
struct Post1_6365a0 {
    static unsigned* Id(unsigned* out) {
        return MAIEngineRev__GetKind(out);
    }
};
// 0x00636620 -> MNotifyVehicleDestroyed__GetKind
struct Post1_636620 {
    static unsigned* Id(unsigned* out) {
        return MNotifyVehicleDestroyed__GetKind(out);
    }
};
// 0x006366A0 -> MNotifyRacePlacement__GetKind
struct Post1_6366a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyRacePlacement__GetKind(out);
    }
};
// 0x00636720 -> MNotifySpeechStatus__GetKind
struct Post1_636720 {
    static unsigned* Id(unsigned* out) {
        return MNotifySpeechStatus__GetKind(out);
    }
};
// 0x006367A0 -> MReqRoadBlock__GetKind
struct Post1_6367a0 {
    static unsigned* Id(unsigned* out) {
        return MReqRoadBlock__GetKind(out);
    }
};
// 0x00636820 -> MNotifySimTick__GetKind
struct Post1_636820 {
    static unsigned* Id(unsigned* out) {
        return MNotifySimTick__GetKind(out);
    }
};
// 0x006368A0 -> MLoadingComplete__GetKind
struct Post1_6368a0 {
    static unsigned* Id(unsigned* out) {
        return MLoadingComplete__GetKind(out);
    }
};
// 0x00636920 -> MBreakerStopCops__GetKind
struct Post1_636920 {
    static unsigned* Id(unsigned* out) {
        return MBreakerStopCops__GetKind(out);
    }
};
// 0x006369A0 -> MSpawnTraffic__GetKind
struct Post1_6369a0 {
    static unsigned* Id(unsigned* out) {
        return MSpawnTraffic__GetKind(out);
    }
};
// 0x00636A20 -> MTriggerEnter__GetKind
struct Post1_636a20 {
    static unsigned* Id(unsigned* out) {
        return MTriggerEnter__GetKind(out);
    }
};
// 0x00636AA0 -> MNotifyMessageDone__GetKind
struct Post1_636aa0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyMessageDone__GetKind(out);
    }
};
// 0x00636B20 -> MStateEnter__GetKind
struct Post1_636b20 {
    static unsigned* Id(unsigned* out) {
        return MStateEnter__GetKind(out);
    }
};
// 0x00636BA0 -> MNotifySpeedTrap__GetKind
struct Post1_636ba0 {
    static unsigned* Id(unsigned* out) {
        return MNotifySpeedTrap__GetKind(out);
    }
};
// 0x00636C20 -> MEnterPostRaceFlow__GetKind
struct Post1_636c20 {
    static unsigned* Id(unsigned* out) {
        return MEnterPostRaceFlow__GetKind(out);
    }
};
// 0x00636CA0 -> MRestartRace__GetKind
struct Post1_636ca0 {
    static unsigned* Id(unsigned* out) {
        return MRestartRace__GetKind(out);
    }
};
// 0x00636D20 -> MSetTrafficSpeed__GetKind
struct Post1_636d20 {
    static unsigned* Id(unsigned* out) {
        return MSetTrafficSpeed__GetKind(out);
    }
};
// 0x00636DA0 -> MControlPathfinder__GetKind
struct Post1_636da0 {
    static unsigned* Id(unsigned* out) {
        return MControlPathfinder__GetKind(out);
    }
};
// 0x00636E20 -> MDeclineEnterCareerEvent__GetKind
struct Post1_636e20 {
    static unsigned* Id(unsigned* out) {
        return MDeclineEnterCareerEvent__GetKind(out);
    }
};
// 0x00636EA0 -> MPerpEscaped__GetKind
struct Post1_636ea0 {
    static unsigned* Id(unsigned* out) {
        return MPerpEscaped__GetKind(out);
    }
};
// 0x00636F20 -> MPursuitOver__GetKind
struct Post1_636f20 {
    static unsigned* Id(unsigned* out) {
        return MPursuitOver__GetKind(out);
    }
};
// 0x00636FA0 -> MStateExit__GetKind
struct Post1_636fa0 {
    static unsigned* Id(unsigned* out) {
        return MStateExit__GetKind(out);
    }
};
// 0x00637020 -> MNotifyRaceTimeExpired__GetKind
struct Post1_637020 {
    static unsigned* Id(unsigned* out) {
        return MNotifyRaceTimeExpired__GetKind(out);
    }
};
// 0x006370A0 -> MNotifyOnlineRaceOver__GetKind
struct Post1_6370a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyOnlineRaceOver__GetKind(out);
    }
};
// 0x00637120 -> MGamePlayMoment__GetKind
struct Post1_637120 {
    static unsigned* Id(unsigned* out) {
        return MGamePlayMoment__GetKind(out);
    }
};
// 0x006371A0 -> MPlayerEnterPursuit__GetKind
struct Post1_6371a0 {
    static unsigned* Id(unsigned* out) {
        return MPlayerEnterPursuit__GetKind(out);
    }
};
// 0x00637220 -> MPursuitBreaker__GetKind
struct Post1_637220 {
    static unsigned* Id(unsigned* out) {
        return MPursuitBreaker__GetKind(out);
    }
};
// 0x006372A0 -> MSetCopAutoSpawnMode__GetKind
struct Post1_6372a0 {
    static unsigned* Id(unsigned* out) {
        return MSetCopAutoSpawnMode__GetKind(out);
    }
};
// 0x00637320 -> MMiscSound__GetKind
struct Post1_637320 {
    static unsigned* Id(unsigned* out) {
        return MMiscSound__GetKind(out);
    }
};
// 0x006373A0 -> MCountdownDone__GetKind
struct Post1_6373a0 {
    static unsigned* Id(unsigned* out) {
        return MCountdownDone__GetKind(out);
    }
};
// 0x00637420 -> MNotifyPursuitLength__GetKind
struct Post1_637420 {
    static unsigned* Id(unsigned* out) {
        return MNotifyPursuitLength__GetKind(out);
    }
};
// 0x006374A0 -> MForcePursuitStart__GetKind
struct Post1_6374a0 {
    static unsigned* Id(unsigned* out) {
        return MForcePursuitStart__GetKind(out);
    }
};
// 0x00637520 -> MSpawnCop__GetKind
struct Post1_637520 {
    static unsigned* Id(unsigned* out) {
        return MSpawnCop__GetKind(out);
    }
};
// 0x006375A0 -> MReqBackup__GetKind
struct Post1_6375a0 {
    static unsigned* Id(unsigned* out) {
        return MReqBackup__GetKind(out);
    }
};
// 0x00637620 -> MNotifyTimer__GetKind
struct Post1_637620 {
    static unsigned* Id(unsigned* out) {
        return MNotifyTimer__GetKind(out);
    }
};
// 0x006376A0 -> MNotifyKnockedOut__GetKind
struct Post1_6376a0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyKnockedOut__GetKind(out);
    }
};
// 0x004C0BE0 -> MMiscSound__GetKind
struct Post2_4c0be0 {
    static unsigned* Id(unsigned* out) {
        return MMiscSound__GetKind(out);
    }
};
// 0x004C0CE0 -> MCountdownDone__GetKind
struct Post2_4c0ce0 {
    static unsigned* Id(unsigned* out) {
        return MCountdownDone__GetKind(out);
    }
};
// 0x004C0D70 -> MNotifyVehicleDestroyed__GetKind
struct Post2_4c0d70 {
    static unsigned* Id(unsigned* out) {
        return MNotifyVehicleDestroyed__GetKind(out);
    }
};
// 0x004C0E00 -> MAIEngineRev__GetKind
struct Post2_4c0e00 {
    static unsigned* Id(unsigned* out) {
        return MAIEngineRev__GetKind(out);
    }
};
// 0x004EB060 -> MMiscSound__GetKind
struct Post2_4eb060 {
    static unsigned* Id(unsigned* out) {
        return MMiscSound__GetKind(out);
    }
};
// 0x004EB0F0 -> MAudioReflection__GetKind
struct Post2_4eb0f0 {
    static unsigned* Id(unsigned* out) {
        return MAudioReflection__GetKind(out);
    }
};
// 0x004EB180 -> MControlPathfinder__GetKind
struct Post2_4eb180 {
    static unsigned* Id(unsigned* out) {
        return MControlPathfinder__GetKind(out);
    }
};
// 0x004EB210 -> MPerpBusted__GetKind
struct Post2_4eb210 {
    static unsigned* Id(unsigned* out) {
        return MPerpBusted__GetKind(out);
    }
};

unsigned SubscribePathfinderControl(void* receiver, void* callback, unsigned target) {
    return Post2<Post2_4eb180>(reinterpret_cast<unsigned>(receiver),
                              reinterpret_cast<unsigned>(callback), target, 0);
}

unsigned SubscribePerpBusted(void* receiver, void* callback, unsigned target) {
    return Post2<Post2_4eb210>(reinterpret_cast<unsigned>(receiver),
                              reinterpret_cast<unsigned>(callback), target, 0);
}
// 0x004EB2A0 -> MGamePlayMoment__GetKind
struct Post2_4eb2a0 {
    static unsigned* Id(unsigned* out) {
        return MGamePlayMoment__GetKind(out);
    }
};
// 0x004EB330 -> MPursuitBreaker__GetKind
struct Post2_4eb330 {
    static unsigned* Id(unsigned* out) {
        return MPursuitBreaker__GetKind(out);
    }
};
// 0x007060B0 -> MNotifySpeechStatus__GetKind
struct Post2_7060b0 {
    static unsigned* Id(unsigned* out) {
        return MNotifySpeechStatus__GetKind(out);
    }
};
// 0x00706140 -> MReqBackup__GetKind
struct Post2_706140 {
    static unsigned* Id(unsigned* out) {
        return MReqBackup__GetKind(out);
    }
};
// 0x007061D0 -> MNotifySpeechStatus__GetKind
struct Post2_7061d0 {
    static unsigned* Id(unsigned* out) {
        return MNotifySpeechStatus__GetKind(out);
    }
};
// 0x00706260 -> MGamePlayMoment__GetKind
struct Post2_706260 {
    static unsigned* Id(unsigned* out) {
        return MGamePlayMoment__GetKind(out);
    }
};
// 0x007062F0 -> MNotifySpeechStatus__GetKind
struct Post2_7062f0 {
    static unsigned* Id(unsigned* out) {
        return MNotifySpeechStatus__GetKind(out);
    }
};
// 0x00706380 -> MMiscSound__GetKind
struct Post2_706380 {
    static unsigned* Id(unsigned* out) {
        return MMiscSound__GetKind(out);
    }
};
// 0x00706450 -> MReqRoadBlock__GetKind
struct Post2_706450 {
    static unsigned* Id(unsigned* out) {
        return MReqRoadBlock__GetKind(out);
    }
};
// 0x007064E0 -> MNotifyMusicFlow__GetKind
struct Post2_7064e0 {
    static unsigned* Id(unsigned* out) {
        return MNotifyMusicFlow__GetKind(out);
    }
};
// 0x0041CBF0 -> MSetCopAutoSpawnMode__GetKind
struct Post3_41cbf0 {
    static unsigned* Id(unsigned* out) {
        return MSetCopAutoSpawnMode__GetKind(out);
    }
};
// 0x0041CC80 -> MSetCopsEnabled__GetKind
struct Post3_41cc80 {
    static unsigned* Id(unsigned* out) {
        return MSetCopsEnabled__GetKind(out);
    }
};
// 0x0041CD10 -> MBreakerStopCops__GetKind
struct Post3_41cd10 {
    static unsigned* Id(unsigned* out) {
        return MBreakerStopCops__GetKind(out);
    }
};
// 0x0041CDA0 -> MForcePursuitStart__GetKind
struct Post3_41cda0 {
    static unsigned* Id(unsigned* out) {
        return MForcePursuitStart__GetKind(out);
    }
};
// 0x0041CEB0 -> MSetTrafficSpeed__GetKind
struct Post3_41ceb0 {
    static unsigned* Id(unsigned* out) {
        return MSetTrafficSpeed__GetKind(out);
    }
};
// 0x0041D220 -> MJackKnife__GetKind
struct Post3_41d220 {
    static unsigned* Id(unsigned* out) {
        return MJackKnife__GetKind(out);
    }
};
// 0x0044C380 -> MPerpBusted__GetKind
struct Post3_44c380 {
    static unsigned* Id(unsigned* out) {
        return MPerpBusted__GetKind(out);
    }
};
// 0x00479140 -> MJumpCut__GetKind
struct Post3_479140 {
    static unsigned* Id(unsigned* out) {
        return MJumpCut__GetKind(out);
    }
};
// 0x006F0150 -> MNotifyMovieFinished__GetKind
struct Post3_6f0150 {
    static unsigned* Id(unsigned* out) {
        return MNotifyMovieFinished__GetKind(out);
    }
};
// 0x00706570 -> MPerpBusted__GetKind
struct Post3_706570 {
    static unsigned* Id(unsigned* out) {
        return MPerpBusted__GetKind(out);
    }
};
// 0x00706600 -> MRestartRace__GetKind
struct Post3_706600 {
    static unsigned* Id(unsigned* out) {
        return MRestartRace__GetKind(out);
    }
};
// 0x00706690 -> MMiscSound__GetKind
struct Post3_706690 {
    static unsigned* Id(unsigned* out) {
        return MMiscSound__GetKind(out);
    }
};
// 0x00706720 -> MUnspawnCop__GetKind
struct Post3_706720 {
    static unsigned* Id(unsigned* out) {
        return MUnspawnCop__GetKind(out);
    }
};
// 0x007067B0 -> MGamePlayMoment__GetKind
struct Post3_7067b0 {
    static unsigned* Id(unsigned* out) {
        return MGamePlayMoment__GetKind(out);
    }
};
// The queue catalog takes addresses of these instances in events/event.cpp.
#define NFS_ACTION_QUEUE_REGISTRATION(subscribe, post) \
    template unsigned Post1<Post1_##subscribe>(unsigned, unsigned, unsigned);
#include "game/message/queues/action_queue_registration_rows.inc"
#undef NFS_ACTION_QUEUE_REGISTRATION

}  // namespace nfs::message

NFS_BIND_CODE(0x006356a0, nfs::message::Post1<nfs::message::Post1_6356a0>);
NFS_DIAGNOSTIC_CODE(0x006356a0, nfs::message::Post1<nfs::message::Post1_6356a0>);
NFS_BIND_CODE(0x00635720, nfs::message::Post1<nfs::message::Post1_635720>);
NFS_DIAGNOSTIC_CODE(0x00635720, nfs::message::Post1<nfs::message::Post1_635720>);
NFS_BIND_CODE(0x006357a0, nfs::message::Post1<nfs::message::Post1_6357a0>);
NFS_DIAGNOSTIC_CODE(0x006357a0, nfs::message::Post1<nfs::message::Post1_6357a0>);
NFS_BIND_CODE(0x00635820, nfs::message::Post1<nfs::message::Post1_635820>);
NFS_DIAGNOSTIC_CODE(0x00635820, nfs::message::Post1<nfs::message::Post1_635820>);
NFS_BIND_CODE(0x006358a0, nfs::message::Post1<nfs::message::Post1_6358a0>);
NFS_DIAGNOSTIC_CODE(0x006358a0, nfs::message::Post1<nfs::message::Post1_6358a0>);
NFS_BIND_CODE(0x00635920, nfs::message::Post1<nfs::message::Post1_635920>);
NFS_DIAGNOSTIC_CODE(0x00635920, nfs::message::Post1<nfs::message::Post1_635920>);
NFS_BIND_CODE(0x006359a0, nfs::message::Post1<nfs::message::Post1_6359a0>);
NFS_DIAGNOSTIC_CODE(0x006359a0, nfs::message::Post1<nfs::message::Post1_6359a0>);
NFS_BIND_CODE(0x00635a20, nfs::message::Post1<nfs::message::Post1_635a20>);
NFS_DIAGNOSTIC_CODE(0x00635a20, nfs::message::Post1<nfs::message::Post1_635a20>);
NFS_BIND_CODE(0x00635aa0, nfs::message::Post1<nfs::message::Post1_635aa0>);
NFS_DIAGNOSTIC_CODE(0x00635aa0, nfs::message::Post1<nfs::message::Post1_635aa0>);
NFS_BIND_CODE(0x00635b20, nfs::message::Post1<nfs::message::Post1_635b20>);
NFS_DIAGNOSTIC_CODE(0x00635b20, nfs::message::Post1<nfs::message::Post1_635b20>);
NFS_BIND_CODE(0x00635ba0, nfs::message::Post1<nfs::message::Post1_635ba0>);
NFS_DIAGNOSTIC_CODE(0x00635ba0, nfs::message::Post1<nfs::message::Post1_635ba0>);
NFS_BIND_CODE(0x00635c20, nfs::message::Post1<nfs::message::Post1_635c20>);
NFS_DIAGNOSTIC_CODE(0x00635c20, nfs::message::Post1<nfs::message::Post1_635c20>);
NFS_BIND_CODE(0x00635ca0, nfs::message::Post1<nfs::message::Post1_635ca0>);
NFS_DIAGNOSTIC_CODE(0x00635ca0, nfs::message::Post1<nfs::message::Post1_635ca0>);
NFS_BIND_CODE(0x00635d20, nfs::message::Post1<nfs::message::Post1_635d20>);
NFS_DIAGNOSTIC_CODE(0x00635d20, nfs::message::Post1<nfs::message::Post1_635d20>);
NFS_BIND_CODE(0x00635da0, nfs::message::Post1<nfs::message::Post1_635da0>);
NFS_DIAGNOSTIC_CODE(0x00635da0, nfs::message::Post1<nfs::message::Post1_635da0>);
NFS_BIND_CODE(0x00635e20, nfs::message::Post1<nfs::message::Post1_635e20>);
NFS_DIAGNOSTIC_CODE(0x00635e20, nfs::message::Post1<nfs::message::Post1_635e20>);
NFS_BIND_CODE(0x00635ea0, nfs::message::Post1<nfs::message::Post1_635ea0>);
NFS_DIAGNOSTIC_CODE(0x00635ea0, nfs::message::Post1<nfs::message::Post1_635ea0>);
NFS_BIND_CODE(0x00635f20, nfs::message::Post1<nfs::message::Post1_635f20>);
NFS_DIAGNOSTIC_CODE(0x00635f20, nfs::message::Post1<nfs::message::Post1_635f20>);
NFS_BIND_CODE(0x00635fa0, nfs::message::Post1<nfs::message::Post1_635fa0>);
NFS_DIAGNOSTIC_CODE(0x00635fa0, nfs::message::Post1<nfs::message::Post1_635fa0>);
NFS_BIND_CODE(0x00636020, nfs::message::Post1<nfs::message::Post1_636020>);
NFS_DIAGNOSTIC_CODE(0x00636020, nfs::message::Post1<nfs::message::Post1_636020>);
NFS_BIND_CODE(0x006360a0, nfs::message::Post1<nfs::message::Post1_6360a0>);
NFS_DIAGNOSTIC_CODE(0x006360a0, nfs::message::Post1<nfs::message::Post1_6360a0>);
NFS_BIND_CODE(0x00636120, nfs::message::Post1<nfs::message::Post1_636120>);
NFS_DIAGNOSTIC_CODE(0x00636120, nfs::message::Post1<nfs::message::Post1_636120>);
NFS_BIND_CODE(0x006361a0, nfs::message::Post1<nfs::message::Post1_6361a0>);
NFS_DIAGNOSTIC_CODE(0x006361a0, nfs::message::Post1<nfs::message::Post1_6361a0>);
NFS_BIND_CODE(0x00636220, nfs::message::Post1<nfs::message::Post1_636220>);
NFS_DIAGNOSTIC_CODE(0x00636220, nfs::message::Post1<nfs::message::Post1_636220>);
NFS_BIND_CODE(0x006362a0, nfs::message::Post1<nfs::message::Post1_6362a0>);
NFS_DIAGNOSTIC_CODE(0x006362a0, nfs::message::Post1<nfs::message::Post1_6362a0>);
NFS_BIND_CODE(0x00636320, nfs::message::Post1<nfs::message::Post1_636320>);
NFS_DIAGNOSTIC_CODE(0x00636320, nfs::message::Post1<nfs::message::Post1_636320>);
NFS_BIND_CODE(0x006363a0, nfs::message::Post1<nfs::message::Post1_6363a0>);
NFS_DIAGNOSTIC_CODE(0x006363a0, nfs::message::Post1<nfs::message::Post1_6363a0>);
NFS_BIND_CODE(0x00636420, nfs::message::Post1<nfs::message::Post1_636420>);
NFS_DIAGNOSTIC_CODE(0x00636420, nfs::message::Post1<nfs::message::Post1_636420>);
NFS_BIND_CODE(0x006364a0, nfs::message::Post1<nfs::message::Post1_6364a0>);
NFS_DIAGNOSTIC_CODE(0x006364a0, nfs::message::Post1<nfs::message::Post1_6364a0>);
NFS_BIND_CODE(0x00636520, nfs::message::Post1<nfs::message::Post1_636520>);
NFS_DIAGNOSTIC_CODE(0x00636520, nfs::message::Post1<nfs::message::Post1_636520>);
NFS_BIND_CODE(0x006365a0, nfs::message::Post1<nfs::message::Post1_6365a0>);
NFS_DIAGNOSTIC_CODE(0x006365a0, nfs::message::Post1<nfs::message::Post1_6365a0>);
NFS_BIND_CODE(0x00636620, nfs::message::Post1<nfs::message::Post1_636620>);
NFS_DIAGNOSTIC_CODE(0x00636620, nfs::message::Post1<nfs::message::Post1_636620>);
NFS_BIND_CODE(0x006366a0, nfs::message::Post1<nfs::message::Post1_6366a0>);
NFS_DIAGNOSTIC_CODE(0x006366a0, nfs::message::Post1<nfs::message::Post1_6366a0>);
NFS_BIND_CODE(0x00636720, nfs::message::Post1<nfs::message::Post1_636720>);
NFS_DIAGNOSTIC_CODE(0x00636720, nfs::message::Post1<nfs::message::Post1_636720>);
NFS_BIND_CODE(0x006367a0, nfs::message::Post1<nfs::message::Post1_6367a0>);
NFS_DIAGNOSTIC_CODE(0x006367a0, nfs::message::Post1<nfs::message::Post1_6367a0>);
NFS_BIND_CODE(0x00636820, nfs::message::Post1<nfs::message::Post1_636820>);
NFS_DIAGNOSTIC_CODE(0x00636820, nfs::message::Post1<nfs::message::Post1_636820>);
NFS_BIND_CODE(0x006368a0, nfs::message::Post1<nfs::message::Post1_6368a0>);
NFS_DIAGNOSTIC_CODE(0x006368a0, nfs::message::Post1<nfs::message::Post1_6368a0>);
NFS_BIND_CODE(0x00636920, nfs::message::Post1<nfs::message::Post1_636920>);
NFS_DIAGNOSTIC_CODE(0x00636920, nfs::message::Post1<nfs::message::Post1_636920>);
NFS_BIND_CODE(0x006369a0, nfs::message::Post1<nfs::message::Post1_6369a0>);
NFS_DIAGNOSTIC_CODE(0x006369a0, nfs::message::Post1<nfs::message::Post1_6369a0>);
NFS_BIND_CODE(0x00636a20, nfs::message::Post1<nfs::message::Post1_636a20>);
NFS_DIAGNOSTIC_CODE(0x00636a20, nfs::message::Post1<nfs::message::Post1_636a20>);
NFS_BIND_CODE(0x00636aa0, nfs::message::Post1<nfs::message::Post1_636aa0>);
NFS_DIAGNOSTIC_CODE(0x00636aa0, nfs::message::Post1<nfs::message::Post1_636aa0>);
NFS_BIND_CODE(0x00636b20, nfs::message::Post1<nfs::message::Post1_636b20>);
NFS_DIAGNOSTIC_CODE(0x00636b20, nfs::message::Post1<nfs::message::Post1_636b20>);
NFS_BIND_CODE(0x00636ba0, nfs::message::Post1<nfs::message::Post1_636ba0>);
NFS_DIAGNOSTIC_CODE(0x00636ba0, nfs::message::Post1<nfs::message::Post1_636ba0>);
NFS_BIND_CODE(0x00636c20, nfs::message::Post1<nfs::message::Post1_636c20>);
NFS_DIAGNOSTIC_CODE(0x00636c20, nfs::message::Post1<nfs::message::Post1_636c20>);
NFS_BIND_CODE(0x00636ca0, nfs::message::Post1<nfs::message::Post1_636ca0>);
NFS_DIAGNOSTIC_CODE(0x00636ca0, nfs::message::Post1<nfs::message::Post1_636ca0>);
NFS_BIND_CODE(0x00636d20, nfs::message::Post1<nfs::message::Post1_636d20>);
NFS_DIAGNOSTIC_CODE(0x00636d20, nfs::message::Post1<nfs::message::Post1_636d20>);
NFS_BIND_CODE(0x00636da0, nfs::message::Post1<nfs::message::Post1_636da0>);
NFS_DIAGNOSTIC_CODE(0x00636da0, nfs::message::Post1<nfs::message::Post1_636da0>);
NFS_BIND_CODE(0x00636e20, nfs::message::Post1<nfs::message::Post1_636e20>);
NFS_DIAGNOSTIC_CODE(0x00636e20, nfs::message::Post1<nfs::message::Post1_636e20>);
NFS_BIND_CODE(0x00636ea0, nfs::message::Post1<nfs::message::Post1_636ea0>);
NFS_DIAGNOSTIC_CODE(0x00636ea0, nfs::message::Post1<nfs::message::Post1_636ea0>);
NFS_BIND_CODE(0x00636f20, nfs::message::Post1<nfs::message::Post1_636f20>);
NFS_DIAGNOSTIC_CODE(0x00636f20, nfs::message::Post1<nfs::message::Post1_636f20>);
NFS_BIND_CODE(0x00636fa0, nfs::message::Post1<nfs::message::Post1_636fa0>);
NFS_DIAGNOSTIC_CODE(0x00636fa0, nfs::message::Post1<nfs::message::Post1_636fa0>);
NFS_BIND_CODE(0x00637020, nfs::message::Post1<nfs::message::Post1_637020>);
NFS_DIAGNOSTIC_CODE(0x00637020, nfs::message::Post1<nfs::message::Post1_637020>);
NFS_BIND_CODE(0x006370a0, nfs::message::Post1<nfs::message::Post1_6370a0>);
NFS_DIAGNOSTIC_CODE(0x006370a0, nfs::message::Post1<nfs::message::Post1_6370a0>);
NFS_BIND_CODE(0x00637120, nfs::message::Post1<nfs::message::Post1_637120>);
NFS_DIAGNOSTIC_CODE(0x00637120, nfs::message::Post1<nfs::message::Post1_637120>);
NFS_BIND_CODE(0x006371a0, nfs::message::Post1<nfs::message::Post1_6371a0>);
NFS_DIAGNOSTIC_CODE(0x006371a0, nfs::message::Post1<nfs::message::Post1_6371a0>);
NFS_BIND_CODE(0x00637220, nfs::message::Post1<nfs::message::Post1_637220>);
NFS_DIAGNOSTIC_CODE(0x00637220, nfs::message::Post1<nfs::message::Post1_637220>);
NFS_BIND_CODE(0x006372a0, nfs::message::Post1<nfs::message::Post1_6372a0>);
NFS_DIAGNOSTIC_CODE(0x006372a0, nfs::message::Post1<nfs::message::Post1_6372a0>);
NFS_BIND_CODE(0x00637320, nfs::message::Post1<nfs::message::Post1_637320>);
NFS_DIAGNOSTIC_CODE(0x00637320, nfs::message::Post1<nfs::message::Post1_637320>);
NFS_BIND_CODE(0x006373a0, nfs::message::Post1<nfs::message::Post1_6373a0>);
NFS_DIAGNOSTIC_CODE(0x006373a0, nfs::message::Post1<nfs::message::Post1_6373a0>);
NFS_BIND_CODE(0x00637420, nfs::message::Post1<nfs::message::Post1_637420>);
NFS_DIAGNOSTIC_CODE(0x00637420, nfs::message::Post1<nfs::message::Post1_637420>);
NFS_BIND_CODE(0x006374a0, nfs::message::Post1<nfs::message::Post1_6374a0>);
NFS_DIAGNOSTIC_CODE(0x006374a0, nfs::message::Post1<nfs::message::Post1_6374a0>);
NFS_BIND_CODE(0x00637520, nfs::message::Post1<nfs::message::Post1_637520>);
NFS_DIAGNOSTIC_CODE(0x00637520, nfs::message::Post1<nfs::message::Post1_637520>);
NFS_BIND_CODE(0x006375a0, nfs::message::Post1<nfs::message::Post1_6375a0>);
NFS_DIAGNOSTIC_CODE(0x006375a0, nfs::message::Post1<nfs::message::Post1_6375a0>);
NFS_BIND_CODE(0x00637620, nfs::message::Post1<nfs::message::Post1_637620>);
NFS_DIAGNOSTIC_CODE(0x00637620, nfs::message::Post1<nfs::message::Post1_637620>);
NFS_BIND_CODE(0x006376a0, nfs::message::Post1<nfs::message::Post1_6376a0>);
NFS_DIAGNOSTIC_CODE(0x006376a0, nfs::message::Post1<nfs::message::Post1_6376a0>);
NFS_BIND_CODE(0x004c0be0, nfs::message::Post2<nfs::message::Post2_4c0be0>);
NFS_DIAGNOSTIC_CODE(0x004c0be0, nfs::message::Post2<nfs::message::Post2_4c0be0>);
NFS_BIND_CODE(0x004c0ce0, nfs::message::Post2<nfs::message::Post2_4c0ce0>);
NFS_DIAGNOSTIC_CODE(0x004c0ce0, nfs::message::Post2<nfs::message::Post2_4c0ce0>);
NFS_BIND_CODE(0x004c0d70, nfs::message::Post2<nfs::message::Post2_4c0d70>);
NFS_DIAGNOSTIC_CODE(0x004c0d70, nfs::message::Post2<nfs::message::Post2_4c0d70>);
NFS_BIND_CODE(0x004c0e00, nfs::message::Post2<nfs::message::Post2_4c0e00>);
NFS_DIAGNOSTIC_CODE(0x004c0e00, nfs::message::Post2<nfs::message::Post2_4c0e00>);
NFS_BIND_CODE(0x004eb060, nfs::message::Post2<nfs::message::Post2_4eb060>);
NFS_DIAGNOSTIC_CODE(0x004eb060, nfs::message::Post2<nfs::message::Post2_4eb060>);
NFS_BIND_CODE(0x004eb0f0, nfs::message::Post2<nfs::message::Post2_4eb0f0>);
NFS_DIAGNOSTIC_CODE(0x004eb0f0, nfs::message::Post2<nfs::message::Post2_4eb0f0>);
NFS_BIND_CODE(0x004eb180, nfs::message::Post2<nfs::message::Post2_4eb180>);
NFS_DIAGNOSTIC_CODE(0x004eb180, nfs::message::Post2<nfs::message::Post2_4eb180>);
NFS_BIND_CODE(0x004eb210, nfs::message::Post2<nfs::message::Post2_4eb210>);
NFS_DIAGNOSTIC_CODE(0x004eb210, nfs::message::Post2<nfs::message::Post2_4eb210>);
NFS_BIND_CODE(0x004eb2a0, nfs::message::Post2<nfs::message::Post2_4eb2a0>);
NFS_DIAGNOSTIC_CODE(0x004eb2a0, nfs::message::Post2<nfs::message::Post2_4eb2a0>);
NFS_BIND_CODE(0x004eb330, nfs::message::Post2<nfs::message::Post2_4eb330>);
NFS_DIAGNOSTIC_CODE(0x004eb330, nfs::message::Post2<nfs::message::Post2_4eb330>);
NFS_BIND_CODE(0x007060b0, nfs::message::Post2<nfs::message::Post2_7060b0>);
NFS_DIAGNOSTIC_CODE(0x007060b0, nfs::message::Post2<nfs::message::Post2_7060b0>);
NFS_BIND_CODE(0x00706140, nfs::message::Post2<nfs::message::Post2_706140>);
NFS_DIAGNOSTIC_CODE(0x00706140, nfs::message::Post2<nfs::message::Post2_706140>);
NFS_BIND_CODE(0x007061d0, nfs::message::Post2<nfs::message::Post2_7061d0>);
NFS_DIAGNOSTIC_CODE(0x007061d0, nfs::message::Post2<nfs::message::Post2_7061d0>);
NFS_BIND_CODE(0x00706260, nfs::message::Post2<nfs::message::Post2_706260>);
NFS_DIAGNOSTIC_CODE(0x00706260, nfs::message::Post2<nfs::message::Post2_706260>);
NFS_BIND_CODE(0x007062f0, nfs::message::Post2<nfs::message::Post2_7062f0>);
NFS_DIAGNOSTIC_CODE(0x007062f0, nfs::message::Post2<nfs::message::Post2_7062f0>);
NFS_BIND_CODE(0x00706380, nfs::message::Post2<nfs::message::Post2_706380>);
NFS_DIAGNOSTIC_CODE(0x00706380, nfs::message::Post2<nfs::message::Post2_706380>);
NFS_BIND_CODE(0x00706450, nfs::message::Post2<nfs::message::Post2_706450>);
NFS_DIAGNOSTIC_CODE(0x00706450, nfs::message::Post2<nfs::message::Post2_706450>);
NFS_BIND_CODE(0x007064e0, nfs::message::Post2<nfs::message::Post2_7064e0>);
NFS_DIAGNOSTIC_CODE(0x007064e0, nfs::message::Post2<nfs::message::Post2_7064e0>);
NFS_BIND_CODE(0x0041cbf0, nfs::message::Post3<nfs::message::Post3_41cbf0>);
NFS_DIAGNOSTIC_CODE(0x0041cbf0, nfs::message::Post3<nfs::message::Post3_41cbf0>);
NFS_BIND_CODE(0x0041cc80, nfs::message::Post3<nfs::message::Post3_41cc80>);
NFS_DIAGNOSTIC_CODE(0x0041cc80, nfs::message::Post3<nfs::message::Post3_41cc80>);
NFS_BIND_CODE(0x0041cd10, nfs::message::Post3<nfs::message::Post3_41cd10>);
NFS_DIAGNOSTIC_CODE(0x0041cd10, nfs::message::Post3<nfs::message::Post3_41cd10>);
NFS_BIND_CODE(0x0041cda0, nfs::message::Post3<nfs::message::Post3_41cda0>);
NFS_DIAGNOSTIC_CODE(0x0041cda0, nfs::message::Post3<nfs::message::Post3_41cda0>);
NFS_BIND_CODE(0x0041ceb0, nfs::message::Post3<nfs::message::Post3_41ceb0>);
NFS_DIAGNOSTIC_CODE(0x0041ceb0, nfs::message::Post3<nfs::message::Post3_41ceb0>);
NFS_BIND_CODE(0x0041d220, nfs::message::Post3<nfs::message::Post3_41d220>);
NFS_DIAGNOSTIC_CODE(0x0041d220, nfs::message::Post3<nfs::message::Post3_41d220>);
NFS_BIND_CODE(0x0044c380, nfs::message::Post3<nfs::message::Post3_44c380>);
NFS_DIAGNOSTIC_CODE(0x0044c380, nfs::message::Post3<nfs::message::Post3_44c380>);
NFS_BIND_CODE(0x00479140, nfs::message::Post3<nfs::message::Post3_479140>);
NFS_DIAGNOSTIC_CODE(0x00479140, nfs::message::Post3<nfs::message::Post3_479140>);
NFS_BIND_CODE(0x006f0150, nfs::message::Post3<nfs::message::Post3_6f0150>);
NFS_DIAGNOSTIC_CODE(0x006f0150, nfs::message::Post3<nfs::message::Post3_6f0150>);
NFS_BIND_CODE(0x00706570, nfs::message::Post3<nfs::message::Post3_706570>);
NFS_DIAGNOSTIC_CODE(0x00706570, nfs::message::Post3<nfs::message::Post3_706570>);
NFS_BIND_CODE(0x00706600, nfs::message::Post3<nfs::message::Post3_706600>);
NFS_DIAGNOSTIC_CODE(0x00706600, nfs::message::Post3<nfs::message::Post3_706600>);
NFS_BIND_CODE(0x00706690, nfs::message::Post3<nfs::message::Post3_706690>);
NFS_DIAGNOSTIC_CODE(0x00706690, nfs::message::Post3<nfs::message::Post3_706690>);
NFS_BIND_CODE(0x00706720, nfs::message::Post3<nfs::message::Post3_706720>);
NFS_DIAGNOSTIC_CODE(0x00706720, nfs::message::Post3<nfs::message::Post3_706720>);
NFS_BIND_CODE(0x007067b0, nfs::message::Post3<nfs::message::Post3_7067b0>);
NFS_DIAGNOSTIC_CODE(0x007067b0, nfs::message::Post3<nfs::message::Post3_7067b0>);
