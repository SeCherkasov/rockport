#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/sim/registered_interface.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/audio/controllers/sound_ai_collision_detail.h"

namespace nfs::audio {
using namespace sound_ai_collision_detail;

void SoundAICollisionController::HandleKnownVehicle(void* event, const Parties& parties, float share) {
    unsigned char* const at = speech_;
    void* const sound = at - 0x48;
    const auto mineA = parties.mineA;
    const auto mineB = parties.mineB;
    const auto nodeA = parties.nodeA;
    const auto nodeB = parties.nodeB;
    // 0x0071BDFB..0x0071BE41.
    void* const me = nodeA != nullptr ? nodeA : nodeB;
    void* const mine = mineA != nullptr ? mineA : mineB;
    void* role = nullptr;
    if (!static_cast<::nfs::sim::RegisteredInterface*>(me)->FindAndPublishKey(
        ::nfs::CodeAddress(0x004040e0u), &role)) {
        return;
    }
    const int what = Slot<IntegerFn>(role, 0x58)(role);
    if (what == 1) {
        // 0x0071BE47..0x0071BEA3.
        ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(
            At<void*>(at, 0x1bc), 2, -1, share);
        Slot<ActionFn>(mine, 0x1c8)(mine);
        if (At<int>(at, 0x18c) != 0) {
            return;
        }
        if (At<int>(at, 0xf0) != 2) {
            return;
        }
        if (!Slot<PredicateFn>(mine, 0x60)(mine)) {
            return;
        }
        Slot<ActionFn>(mine, 0x110)(mine);
        ::nfs::Named<NotifyActorsFn>(&::nfs::sweep28::NotifyOthers_708470)(sound, mine);
        return;
    }
    if (what != 0) {
        return;
    }

    void* const other = me == nodeA ? nodeB : nodeA;
    if (other == nullptr) return;
    ImpactState impact;
    impact.lively = HasActiveCollisionFactors(other);
    RestartPursuitForFirstImpact(mine);
    impact.rammed = ObserveRoadblockImpact(other, share);
    impact.smacked = IsSmackableVehicle(other);
    // The borrowed vector buffers stay live through the response callbacks.
    ContactGeometry geometry;
    const int how = ClassifyContact(event, parties, me, other, geometry);
    if (how == 0) return;
    if (!MayReportVehicleImpact(mine, impact)) return;
    PublishVehicleImpact(mine, how, share);
}

unsigned char SoundAICollisionController::HasActiveCollisionFactors(void* other) {
    unsigned char lively = 0;
    void* held = nullptr;
    if (::nfs::CodeAt<FetchInterfaceFn>(0x0040e3b0u)(other, &held)) {
        void* record = Slot<ObjectFn>(held, 0x8)(held);
        volatile float first = ::nfs::CodeAt<ClampTuningBitsFn>(0x00401d70u)(At<unsigned>(record, 0x18), 0.0f, 1.0f);
        record = Slot<ObjectFn>(held, 0x8)(held);
        const float second = ::nfs::CodeAt<ClampTuningBitsFn>(0x00401d70u)(At<unsigned>(record, 0x1c), 0.0f, 1.0f);
        const float firstValue = first;
        if (firstValue > Global<const float>(NFS_AT(sharedFloatZero)) ||
            second > Global<const float>(NFS_AT(sharedFloatZero))) {
            lively = 1;
        }
    }

    return lively;
}

void SoundAICollisionController::RestartPursuitForFirstImpact(void* mine) {
    unsigned char* const at = speech_;
    // 0x0071BF50..0x0071BFE9: the first hit of a pursuit that has not
    // had one: clear the playback and restart the flow.
    if (At<int>(at, 0xf0) == 1 && (At<unsigned>(at, 0xc) & 0x200u) == 0u) {
        void* const flow = At<void*>(at, 0x1b4);
        const int state = At<int>(flow, 0x10);
        if (state != 4 && state != 1 && state != 5 &&
            ::nfs::Named<BeginFlowFn>(&::nfs::sweep28::BeginIfIdle_7007b0)(flow)) {
            void* const manager = NFS_OBJ(bss_00992230);
            if (manager != nullptr) {
                ::nfs::Named<ClearPlaybackFn>(&::nfs::audio::ReleaseVectorTable_70e570)();
                Slot<ActionFn>(manager, 0x48)(manager);
                At<unsigned>(at, 0x1dc) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
                Slot<ActionFn>(mine, 0x1cc)(mine);
                void* const again = At<void*>(at, 0x1b4);
                At<int>(again, 0x10) = At<int>(again, 0x10) == 4 ? 5 : 1;
                void* const next = At<void*>(at, 0x1b4);
                Slot<ImpactLevelFn>(next, 0xc)(next, 2);
                void* const last = At<void*>(at, 0x1b4);
                Slot<ActionFn>(last, 0x4)(last);
                At<unsigned>(at, 0xc) |= 0x200u;
            }
        }
    }

}

unsigned char SoundAICollisionController::ObserveRoadblockImpact(void* other, float share) {
    unsigned char* const at = speech_;
    void* const sound = at - 0x48;
    unsigned char rammed = 0;
    // 0x0071BFF0..0x0071C04E: a roadblock hit, or the observation 3.
    {
        void* const roadblock =
            ::nfs::Named<RoadblockFn>(&::nfs::audio::GetRoadblock_704e00)(sound);
        void* match = nullptr;
        if (roadblock != nullptr) {
            void** const table = *static_cast<void***>(roadblock);
            const unsigned id = Slot<WordFn>(other, 0x34)(other);
            match = reinterpret_cast<MatchRoadblockFn*>(table[0x58 / 4])(
                roadblock, id);
        }
        if (match != nullptr) {
            rammed = 1;
            if (::nfs::sim::RegisteredInterface::SharesRegistry(match,
                                                            other)) {
                ::nfs::Named<RoadblockImpactFn>(&::nfs::sweep03::Speech_RoadblockFlow_NailedSomethingInRB)(
                    At<void*>(at, 0x1c0), 0x40u);
            }
        } else {
            ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(
                At<void*>(at, 0x1bc), 3, -1, share);
        }
    }

    return rammed;
}

unsigned char SoundAICollisionController::IsSmackableVehicle(void* other) {
    void* role = nullptr;
    unsigned char smacked = 0;
    // 0x0071C053..0x0071C088: three collections count as a smack.
    static_cast<::nfs::sim::RegisteredInterface*>(other)->FindAndPublishKey(
        ::nfs::CodeAddress(0x004040e0u), &role);
    if (role != nullptr) {
        void* const instance = Slot<ObjectFn>(role, 0x48)(role);
        const unsigned collection =
            ::nfs::attrib::HandleGetCollectionKey(
                reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
        if (collection == 0x38b38226u || collection == 0x54b10e38u ||
            collection == 0x2e149eacu) {
            smacked = 1;
        }
    }

    return smacked;
}

int SoundAICollisionController::ClassifyContact(void* event, const Parties& parties, void* me, void* other, ContactGeometry& geometry) {
    const auto mineA = parties.mineA;
    // 0x0071C08D..0x0071C19C: the two cars, the event's vectors.
    void* const meCar = Slot<ObjectFn>(me, 0x54)(me);
    void* const otherCar = Slot<ObjectFn>(other, 0x54)(other);
    unsigned char* const record = static_cast<unsigned char*>(event);
    ::nfs::CopyWords(geometry.pointMine, mineA != nullptr ? record + 0x30
                                                 : record + 0x40, 3u);
    ::nfs::CopyWords(geometry.pointOther, mineA != nullptr ? record + 0x40
                                                  : record + 0x30, 3u);
    ::nfs::CopyWords(geometry.normal, record + 0x10, 3u);
    Slot<VectorFn>(otherCar, 0x34)(otherCar, geometry.otherAhead);
    Slot<VectorFn>(otherCar, 0x4c)(otherCar, geometry.otherSize);
    {
        const unsigned id = Slot<WordFn>(other, 0x34)(other);
        ::nfs::CopyWords(geometry.otherMove,
                         id == At<unsigned>(record, 0x3c) ? record + 0x50
                                                          : record + 0x60,
                         3u);
    }
    Slot<VectorFn>(meCar, 0x34)(meCar, geometry.meAhead);
    Slot<VectorFn>(meCar, 0x4c)(meCar, geometry.meSize);
    {
        const unsigned id = Slot<WordFn>(me, 0x34)(me);
        ::nfs::CopyWords(geometry.meMove,
                         id == At<unsigned>(record, 0x3c) ? record + 0x50
                                                          : record + 0x60,
                         3u);
    }

    // 0x0071C19C..0x0071C220: the heading agreement, kept wide, and the
    // two speeds along the geometry.normal, rounded (fstp).
    const long double heading =
        (static_cast<long double>(geometry.otherAhead[0]) * geometry.meAhead[0] +
         static_cast<long double>(geometry.otherAhead[2]) * geometry.meAhead[2]) +
        static_cast<long double>(geometry.otherAhead[1]) * geometry.meAhead[1];
    volatile float otherAlong = __builtin_fabsl(
        (static_cast<long double>(geometry.normal[0]) * geometry.otherMove[0] +
         static_cast<long double>(geometry.normal[2]) * geometry.otherMove[2]) +
        static_cast<long double>(geometry.normal[1]) * geometry.otherMove[1]);
    volatile float meAlong = __builtin_fabsl(
        (static_cast<long double>(geometry.meMove[0]) * geometry.normal[0] +
         static_cast<long double>(geometry.meMove[2]) * geometry.normal[2]) +
        static_cast<long double>(geometry.meMove[1]) * geometry.normal[1]);

    // 0x0071C224..0x0071C457: how the cars met: 7 side by side,
    // 1 end on, 3 and 2 at an angle, 5 head on.
    int how = 8;
    bool go;
    if (heading >= Global<const float>(NFS_AT(sharedFloat0p7))) {
        if (static_cast<long double>(geometry.otherSize[0]) *
                    Global<const float>(NFS_AT(sharedFloatThreeQuarters)) <
                __builtin_fabsl(static_cast<long double>(geometry.pointMine[0])) &&
            static_cast<long double>(geometry.meSize[0]) *
                    Global<const float>(NFS_AT(sharedFloatThreeQuarters)) <
                __builtin_fabsl(static_cast<long double>(geometry.pointOther[0]))) {
            // 0x0071C26F..0x0071C287.
            const float otherValue = otherAlong;
            if (otherValue > meAlong) {
                return 0;
            }
            how = 7;
        } else {
            // 0x0071C289..0x0071C2F4.
            if (!(static_cast<long double>(geometry.meSize[2]) *
                      Global<const float>(NFS_AT(sharedFloatThreeQuarters)) <=
                  geometry.pointOther[2])) {
                return 0;
            }
            if (!(static_cast<long double>(geometry.otherSize[2]) *
                      Global<const float>(NFS_AT(sharedFloatNegative0p75)) >=
                  geometry.pointMine[2])) {
                return 0;
            }
            volatile float meLength =
                ::nfs::Named<::nfs::math::LengthOf_410180Fn>(&::nfs::math::LengthOf_410180)(geometry.meMove);
            const long double otherLength =
                ::nfs::Named<::nfs::math::LengthOf_410180Fn>(&::nfs::math::LengthOf_410180)(geometry.otherMove);
            go = otherLength < meLength ? true : false;
            how = 1;
            if (!go) {
                return 0;
            }
        }
    } else if (heading > Global<const float>(NFS_AT(sharedFloatNegative0p7)) &&
               heading < Global<const float>(NFS_AT(sharedFloat0p7))) {
        // 0x0071C3E1..0x0071C429.
        if (static_cast<long double>(geometry.meSize[2]) *
                Global<const float>(NFS_AT(sharedFloat0p7)) <=
            geometry.pointOther[2]) {
            go = true;
            how = 3;
        } else {
            go = false;
        }
        if (static_cast<long double>(geometry.otherSize[2]) *
                Global<const float>(NFS_AT(sharedFloat0p7)) <=
            geometry.pointMine[2]) {
            how = 2;
        }
        if (!go) {
            return 0;
        }
    } else {
        // 0x0071C42E..0x0071C457.
        if (!(heading <= Global<const float>(NFS_AT(sharedFloatNegative0p7)))) {
            return 0;
        }
        const float meValue = meAlong;
        if (!(meValue > otherAlong)) {
            return 0;
        }
        how = 5;
    }

    return how;
}

bool SoundAICollisionController::MayReportVehicleImpact(void* mine, const ImpactState& impact) {
    unsigned char* const at = speech_;
    // 0x0071C2FA..0x0071C37D.
    At<unsigned>(at, 0x1dc) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    if (mine == nullptr) {
        return false;
    }
    if (impact.rammed != 0 || impact.smacked != 0 || impact.lively != 0) {
        return false;
    }
    if ((At<unsigned>(at, 0xc) & 0x400u) != 0u) {
        return false;
    }
    Slot<ActionFn>(mine, 0x1cc)(mine);
    const int pursuit = At<int>(at, 0xf0);
    if (pursuit == 1 || pursuit == 0x3e7) {
        return false;
    }
    if (Slot<PredicateFn>(mine, 0x6c)(mine)) {
        return false;
    }
    if (!Slot<PredicateFn>(mine, 0x60)(mine)) {
        return false;
    }

    return true;
}

void SoundAICollisionController::PublishVehicleImpact(void* mine, int how, float share) {
    unsigned char* const at = speech_;
    // 0x0071C383..0x0071C572: by the speed share.
    if (share > Global<const float>(NFS_AT(sharedFloat0p15)) &&
        share <= Global<const float>(NFS_AT(sharedFloatHalf))) {
        if (how == 1) {
            Slot<ImpactLevelFn>(mine, 0x178)(mine, how);
        } else if (how == 3) {
            Slot<ImpactLevelFn>(mine, 0x184)(mine, 1);
        } else if (how == 5) {
            Slot<ImpactLevelFn>(mine, 0x17c)(mine, 1);
        } else if (how == 7) {
            Slot<ImpactLevelFn>(mine, 0x180)(mine, 1);
        }
        return;
    }
    if (share > Global<const float>(NFS_AT(sharedFloatHalf)) &&
        share <= Global<const float>(NFS_AT(sharedFloatThreeQuarters))) {
        const long double roll =
            ::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(1.0f);
        if (!(roll < Global<const float>(NFS_AT(rdata_008B1D84)))) {
            Slot<ActionFn>(mine, 0x10)(mine);
        } else if (how == 1) {
            Slot<ImpactLevelFn>(mine, 0x178)(mine, 2);
        } else if (how == 3) {
            Slot<ImpactLevelFn>(mine, 0x184)(mine, 2);
        } else if (how == 5) {
            Slot<ImpactLevelFn>(mine, 0x17c)(mine, 2);
        } else if (how == 7) {
            Slot<ImpactLevelFn>(mine, 0x180)(mine, 2);
        } else {
            Slot<ActionFn>(mine, 0x10)(mine);
        }
        return;
    }
    if (share > Global<const float>(NFS_AT(sharedFloatThreeQuarters))) {
        Slot<ActionFn>(mine, 0x14)(mine);
    }
    return;
}

}  // namespace nfs::audio

#endif
