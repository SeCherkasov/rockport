#if defined(__i386__)
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/audio/legacy/soundai.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/registered_interface.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/audio/controllers/sound_ai_collision_detail.h"
#include <type_traits>

namespace nfs::audio {
using namespace sound_ai_collision_detail;

namespace {
unsigned CountRoadblockPieces(void* pieces) {
    const unsigned first = At<unsigned>(pieces, 4);
    if (first == 0) return 0;
    const unsigned byteDistance = At<unsigned>(pieces, 8) - first;
    return static_cast<unsigned>(static_cast<int>(byteDistance) >> 2);
}

// Only this stage owns an attribute handle. Finalize is deliberately explicit:
// no new exception cleanup is introduced beyond the accepted body.
class CollisionSmackablePoints {
public:
    explicit CollisionSmackablePoints(void* source) {
        ::nfs::CodeAt<BindSmackableFn>(0x00407cc0u)(&handle_, source);
    }
    CollisionSmackablePoints(const CollisionSmackablePoints&) = delete;
    CollisionSmackablePoints& operator=(const CollisionSmackablePoints&) = delete;
    int Points() {
        return *::nfs::CodeAt<SmackablePointsFn>(0x00407d30u)(&handle_);
    }
    void Finalize() {
        ::nfs::Named<ReleaseSmackableFn>(&::nfs::attrib::HandleRelease)(&handle_);
    }
private:
    ::nfs::attrib::CollectionHandle handle_;
};
static_assert(std::is_trivially_destructible_v<CollisionSmackablePoints>);
}  // namespace

void SoundAICollisionController::HandlePlayerCollision(void* event, const Parties& parties) {
    unsigned char* const at = speech_;
    const auto nodeA = parties.nodeA;
    const auto nodeB = parties.nodeB;
    // 0x0071C577..0x0071C5DF: neither is known: the player's car against
    // the two parties.
    void* mine = nullptr;
    void* const player = ::nfs::CodeAt<PlayerFn>(0x00425200u)(1);
    if (player == nullptr) {
        return;
    }
    void* chosen;
    if (::nfs::sim::RegisteredInterface::SharesRegistry(
            Slot<ObjectFn>(player, 0x4)(player), nodeA)) {
        chosen = nodeA;
    } else {
        if (!::nfs::sim::RegisteredInterface::SharesRegistry(
                Slot<ObjectFn>(player, 0x4)(player), nodeB)) {
            return;
        }
        chosen = nodeB;
    }
    static_cast<::nfs::sim::RegisteredInterface*>(chosen)->FindAndPublishKey(
        ::nfs::CodeAddress(0x004040e0u), &mine);
    if (mine == nullptr) {
        return;
    }

    // 0x0071C5E5..0x0071C62C: the party that is not the player's.
    void* party = nodeB;
    {
        void* const owner = Slot<ObjectFn>(mine, 0x4)(mine);
        if (Slot<WordFn>(owner, 0x34)(owner) !=
            At<unsigned>(event, 0x3c)) {
            party = nodeA;
        }
    }
    void* part = nullptr;
    if (party != nullptr) {
        part = Slot<ObjectFn>(party, 0x80)(party);
    }
    void* role = nullptr;
    if (party != nullptr) {
        static_cast<::nfs::sim::RegisteredInterface*>(party)->FindAndPublishKey(
            ::nfs::CodeAddress(0x004040e0u), &role);
    }

    // 0x0071C631..0x0071C687: the clamped speed share, from the tuning
    // entries at +0x134.
    float level;
    {
        volatile float speed =
            static_cast<long double>(At<float>(event, 0x5c)) +
            At<float>(event, 0x6c);
        volatile float lowEnd =
            static_cast<long double>(*::nfs::CodeAt<TuningEntryFn>(0x006fe870u)(at + 0x134, 0u)) *
            Global<const float>(NFS_AT(sharedMetresPerSecondPerMilePerHour));
        const long double highEnd =
            static_cast<long double>(*::nfs::CodeAt<TuningEntryFn>(0x006fe870u)(at + 0x134, 1u)) *
            Global<const float>(NFS_AT(sharedMetresPerSecondPerMilePerHour));
        const float lowRounded = lowEnd;
        const float ratio = (static_cast<long double>(speed) - lowRounded) /
                            (highEnd - lowRounded);
        level = ::nfs::Named<::nfs::math::Clamp_401d70Fn>(&::nfs::math::Clamp_401d70)(ratio, 0.0f, 1.0f);
    }

    // 0x0071C68B..0x0071C70C.
    {
        void* const owner = Slot<ObjectFn>(mine, 0x4)(mine);
        const unsigned id = Slot<WordFn>(owner, 0x34)(owner);
        unsigned char* const record = static_cast<unsigned char*>(event);
        volatile float closing =
            ::nfs::Named<::nfs::math::LengthOf_410180Fn>(&::nfs::math::LengthOf_410180)(reinterpret_cast<
                const float*>(id == At<unsigned>(event, 0x3c) ? record + 0x50
                                                              : record + 0x60));
        void* const outer = Slot<ObjectFn>(mine, 0x4)(mine);
        void* const body = Slot<ObjectFn>(outer, 0x54)(outer);
        const long double top = Slot<WideValueFn>(body, 0x2c)(body);
        const float by = closing;
        long double ratio;
        if (by > Global<const float>(NFS_AT(sharedFloatZero))) {
            ratio = top / by;
        } else {
            ratio = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
        }
        const long double limit =
            static_cast<long double>(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) -
            At<float>(At<void*>(at, 0x13c), 0x98);
        if (ratio < limit) {
            At<unsigned>(at, 0x1d8) = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        }
    }

    AwardSceneryPoints(part);
    ObserveRoadblockPieces(part, level);
    ObservePlayerParty(role, level);
}

void SoundAICollisionController::AwardSceneryPoints(void* part) {
    unsigned char* const at = speech_;
    // 0x0071C712..0x0071C778: points for smacking something.
    if (part != nullptr) {
        ::nfs::attrib::HandleGetCollectionKey(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(Slot<ObjectFn>(part, 0x44)(part)));
        if (Slot<PredicateFn>(part, 0x54)(part) && At<int>(at, 0x18c) == 2) {
            void* const source = Slot<ObjectFn>(part, 0x44)(part);
            CollisionSmackablePoints smackable(source);
            At<int>(at, 0x108) += smackable.Points();
            smackable.Finalize();
        }
    }

}

void SoundAICollisionController::ObserveRoadblockPieces(void* part, float level) {
    unsigned char* const at = speech_;
    void* const sound = at - 0x48;
    // 0x0071C77D..0x0071C83A: every roadblock piece that is the part.
    if (::nfs::Named<RoadblockFn>(&::nfs::audio::GetRoadblock_704e00)(sound) != nullptr) {
        void* const roadblock =
            ::nfs::Named<RoadblockFn>(&::nfs::audio::GetRoadblock_704e00)(sound);
        void* const pieces =
            Slot<ObjectFn>(roadblock, 0x54)(roadblock);
        if (CountRoadblockPieces(pieces) > 0u) {
            void** cursor = At<void**>(pieces, 0x4);
            if (cursor != At<void**>(pieces, 0x8)) {
                do {
                    if (::nfs::sim::RegisteredInterface::SharesRegistry(*cursor,
                                                                    part) &&
                        part != nullptr) {
                        const unsigned collection =
                            ::nfs::attrib::HandleGetCollectionKey(
                                reinterpret_cast<::nfs::attrib::CollectionHandle*>(Slot<ObjectFn>(part, 0x44)(part)));
                        void* const flow = At<void*>(at, 0x1c0);
                        if (collection == 0xca89ef8fu) {
                            ::nfs::Named<RoadblockImpactFn>(&::nfs::sweep03::Speech_RoadblockFlow_NailedSomethingInRB)(flow,
                                                                       0x10u);
                            void* const cop =
                                ::nfs::audio::SoundAI::FindClosestCop(
                                    sound, 0, 1);
                            const int id =
                                cop != nullptr
                                    ? Slot<IntegerFn>(cop, 0x30)(cop)
                                    : -1;
                            ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(
                                At<void*>(at, 0x1bc), 0xe, id, level);
                        } else {
                            ::nfs::Named<RoadblockImpactFn>(&::nfs::sweep03::Speech_RoadblockFlow_NailedSomethingInRB)(flow,
                                                                       0x20u);
                        }
                    }
                    ++cursor;
                } while (cursor != At<void**>(pieces, 0x8));
            }
        }
    }

}

void SoundAICollisionController::ObservePlayerParty(void* role, float level) {
    unsigned char* const at = speech_;
    void* const sound = at - 0x48;
    // 0x0071C83C..0x0071C90B: what the other party is.
    if (role == nullptr) {
        return;
    }
    const int what = Slot<IntegerFn>(role, 0x58)(role);
    if (what == 0) {
        ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(At<void*>(at, 0x1bc), 6,
                                                    -1, level);
        return;
    }
    if (what != 1 && what != 4) {
        return;
    }
    ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(At<void*>(at, 0x1bc), 7, -1,
                                                level);
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(sound, 1, 1);
    int id = -1;
    if (cop != nullptr) {
        id = Slot<IntegerFn>(cop, 0x30)(cop);
    }
    if (*Slot<WordPointerFn>(role, 0x44)(role) !=
            NFS_OBJ(tractorVehicleKindHash) &&
        *Slot<WordPointerFn>(role, 0x44)(role) !=
            NFS_OBJ(trailerVehicleKindHash)) {
        ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(At<void*>(at, 0x1bc), 7,
                                                    id, level);
    } else if (level >= At<float>(At<void*>(at, 0x13c), 0x54)) {
        ::nfs::Named<ObserveSpeechFn>(&::nfs::audio::Speech_Observer_Observe)(At<void*>(at, 0x1bc),
                                                    0xc, id, level);
    }
    if (level >= At<float>(At<void*>(at, 0x13c), 0x54)) {
        ++At<int>(at, 0x104);
    }
}

}  // namespace nfs::audio

#endif
