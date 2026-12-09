#include "game/ai/ai_asset_names.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/race/status/race_publication.h"
#include "game/ai/actions/activity_names.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "core/hash.h"
#include "game/race/parameters/race_parameters.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/containers/linked_list.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::message {
unsigned* MReqRoadBlock__GetKind(unsigned*);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

using HashFn = unsigned(const char*);
using FindValueFn = void* NFS_THISCALL(void*, unsigned);
using KindOutFn = unsigned*(unsigned*);
using PostFn = void NFS_THISCALL(void*);
constexpr auto kWorld = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kChain = NFS_DATA_LOCATION(bss_0092C668);

constexpr auto kHeliText = NFS_DATA_LOCATION(copHelicopterName);
constexpr auto kCreatedText = NFS_DATA_LOCATION(rdata_00892EE8);
constexpr auto kPursuitText = NFS_DATA_LOCATION(aiPursuitActivityName);

constexpr unsigned kDriverKey = 0x004038e0u;
constexpr unsigned kSeatKey = 0x00402820u;
constexpr unsigned kReleaseKey = 0x004028f0u;
constexpr unsigned kPursuitKey = 0x004038c0u;

}  // namespace

bool AICopManager::MayTrackPursuitStatistics() {
    void* const world = Global<void*>(NFS_LOCATION_ADDRESS(kWorld));
    if (world == nullptr || At<int>(world, 0x1960u) != 1) {
        return true;
    }
    void* const reader = At<void*>(world, 0x1968u);
    if (reader == nullptr) {
        return false;
    }
    return static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(reader)->ReadFlag(0x2b1f54f6u, 7u)) != 0;
}

namespace {
bool HandUnitToHolder(void* unit, bool lead) {
    void* const holder = cop::TableOf<cop::UpdateVehicleTable>(unit).ai(unit);
    void* const front = cop::TableOf<cop::PursuitVehicleAITable>(holder).ownerPursuit(holder);
    if (front != nullptr) {
        cop::TableOf<cop::ManagedPursuitTable>(front).detach(front, unit);
        return true;
    }

    void* const other = cop::TableOf<cop::UpdateVehicleTable>(unit).ai(unit);
    if (cop::TableOf<cop::PursuitVehicleAITable>(other).roadblock(other) == nullptr) {
        return false;
    }

    if (lead) {
        void* const again = cop::TableOf<cop::UpdateVehicleTable>(unit).ai(unit);
        void* const back = cop::TableOf<cop::PursuitVehicleAITable>(again).roadblock(again);
        void* const inner = cop::TableOf<cop::RoadblockTable>(back).owner(back);
        if (inner != nullptr) {
            cop::TableOf<cop::ManagedPursuitTable>(inner).removeUnit(inner, unit);
        }
    }

    void* const last = cop::TableOf<cop::UpdateVehicleTable>(unit).ai(unit);
    void* const seat = cop::TableOf<cop::PursuitVehicleAITable>(last).roadblock(last);
    cop::TableOf<cop::ManagedPursuitTable>(seat).remove(seat, unit);
    return true;
}

}  // namespace

void AICopManager::RequestRoadblock(void* unit, [[maybe_unused]] void* chosen) {
    const unsigned char made = CreateRoadblock(unit, nullptr);

    const unsigned tag =
        ::nfs::HashString_5cc240(Text(NFS_LOCATION_ADDRESS(kCreatedText)));

    unsigned kind = 0u;
    ::nfs::Named<KindOutFn>(&::nfs::message::MReqRoadBlock__GetKind)(&kind);

    unsigned char notice[0x14];
    At<unsigned>(notice, 0x0u) = kind;
    At<unsigned>(notice, 0x4u) = tag;
    At<unsigned>(notice, 0x8u) = 0x14u;
    At<unsigned>(notice, 0xcu) = 0u;
    At<unsigned>(notice, 0x10u) = made == 1u ? 1u : 0u;
    ::nfs::Named<PostFn>(&::nfs::frontend::Hermes_Message_Deliver)(notice);

    if (made == 1u) {
        roadblockCandidate = nullptr;
        roadblockPriority = 0;
    }
}

void AICopManager::DetachPursuitVehicles(void* unit) {
    void** cursor = cachedVehicles;
    if (cursor == cachedVehicles + cachedVehicleCount) {
        return;
    }
    do {
        void* const member = *cursor;
        void* const holder = cop::TableOf<cop::UpdateVehicleTable>(member).ai(member);
        void* const front = cop::TableOf<cop::PursuitVehicleAITable>(holder).ownerPursuit(holder);
        if (front != nullptr &&
            cop::Registry(front) == cop::Registry(unit)) {
            cop::TableOf<cop::ManagedPursuitTable>(unit).detach(unit, member);
            void* const driver = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
                cop::Registry(member), CodeAddress(kDriverKey));
            if (driver != nullptr) {
                cop::TableOf<cop::UpdateReleaseTable>(driver).reset(driver);
            }
        }
        ++cursor;
    } while (cursor !=
             cachedVehicles + cachedVehicleCount);
}

void AICopManager::ReparentPursuit(void* pivot) {
    const unsigned wanted =
        ::nfs::HashString_5cc240(Text(NFS_LOCATION_ADDRESS(kPursuitText)));

    void* made = nullptr;
    for (cop::Factory* entry = Global<cop::Factory*>(NFS_LOCATION_ADDRESS(kChain));
         entry != nullptr; entry = entry->next) {
        if (entry->key == wanted) {
            made = cop::CreateWithEmptyContext(entry->create);
            break;
        }
    }

    // The missing-factory path still reads the native null object's registry.
    void* const holder = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
        cop::Registry(::nfs::Opaque(made)), CodeAddress(kPursuitKey));

    void* const board = &field_2c;
    cop::TableOf<cop::PursuitBoardTable>(board).adopt(board, holder);

    void* const carried = static_cast<cop::SubjectView*>(pivot)->vehicle;
    if (carried != nullptr) {
        void* const seat = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
            cop::Registry(carried), CodeAddress(kSeatKey));
        if (seat != nullptr) {
            cop::TableOf<cop::PursuitSeatTable>(seat).attach(seat, holder);
        }
    }

    void* const own = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
        cop::Registry(holder), CodeAddress(kSeatKey));
    if (own != nullptr) {
        cop::TableOf<cop::PursuitSeatTable>(own).attach(own, static_cast<cop::SubjectView*>(pivot)->vehicle);
    }

    cop::TableOf<cop::ManagedPursuitTable>(holder).attach(holder, patrolCandidate);
}

void* AICopManager::SurveyPursuitVehicles() {
    // 0x0043E8EE. The row of units, walked with the bound re-read each pass.
    void* chosen = nullptr;
    void** cursor = cachedVehicles;
    if (cursor != cachedVehicles + cachedVehicleCount) {
        do {
            void* const unit = *cursor;
            const bool lead = cop::TableOf<cop::UpdateVehicleTable>(unit).out(unit) != 0;
            if (cop::TableOf<cop::UpdateVehicleTable>(unit).active(unit) != 0 && !lead) {
                const unsigned* const tag = cop::TableOf<cop::UpdateVehicleTable>(unit).key(unit);
                if (*tag == ::nfs::car::HelicopterVehicleKind()) {
                    chosen = unit;
                }
            } else {
                const bool handed = HandUnitToHolder(unit, lead);
                const bool allowed = MayTrackPursuitStatistics();
                if (lead && handed && allowed) {
                    const int total = static_cast<int>(++destroyedCars);
                    ::nfs::attrib::GameplayManager::Current()->TrackValue(::nfs::attrib::pursuit_stat_names::PoliceDestroyed(), static_cast<float>(total));
                }
            }
            ++cursor;
        } while (cursor !=
                 cachedVehicles + cachedVehicleCount);
    }

    return chosen;
}

struct AICopManager::PursuitUpdate {
    AICopManager* manager;
    containers::NodeList completed;
    containers::RingLinks* head;
    void* chosen;
    void* pivot;
    bool armed;
};

void AICopManager::AdvancePursuits(PursuitUpdate& update) {
    auto* const head = update.head;

    void* pivot = nullptr;
    if (patrolCandidate != nullptr) {
        void* const seat = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
            cop::Registry(patrolCandidate), CodeAddress(kDriverKey));
        if (seat != nullptr) {
            pivot = cop::TableOf<cop::DriverGoalTable>(seat).pursuit(seat);
        }
    }

    update.pivot = pivot;
    // 0x0043EAA1. The ring of units the pursuit holds.
    bool requested = false;
    cop::Links* node = pursuits.head->next;
    if (node != pursuits.head) {
        do {
            void* const unit = reinterpret_cast<cop::UnitNode*>(node)->unit;
            void* value = unit;

            if (patrolCandidate != nullptr && pivot != nullptr &&
                cop::TableOf<cop::ManagedPursuitTable>(unit).accepts(unit, pivot) != 0) {
                cop::TableOf<cop::ManagedPursuitTable>(unit).attach(unit, patrolCandidate);
                patrolCandidate = nullptr;
            }

            if (cop::TableOf<cop::ManagedPursuitTable>(unit).finished(unit) != 0) {
                // 0x0043EB06. push_back, spelled the way MSVC inlined it.
                auto* const made = static_cast<containers::RingLinks*>(
                    containers::NodeList::CreateWordNode(1u, head, head->previous, &value));
                update.completed.AddSize(1u);
                head->previous = made;
                static_cast<containers::RingLinks*>(made->previous)->next = made;

                if (cop::TableOf<cop::ManagedPursuitTable>(unit).primary(unit) != 0) {
                    field_a4 = 0;
                    ::nfs::attrib::GameplayManager::Current()->NotifyPursuitEnded(0);
                }
                if (cop::TableOf<cop::ManagedPursuitTable>(unit).primary(unit) == 0) {
                    void* const bus =
                        &field_54;
                    cop::TableOf<cop::PursuitBusTable>(bus).finished(bus, unit);
                }
                PublishPursuitOutcome(unit);
            } else {
                // 0x0043EB7C.
                UpdateSupport(unit);

                if (activeCars < wantedCars &&
                    roadblockCandidate == nullptr) {
                    const char* const name = cop::TableOf<cop::ManagedPursuitTable>(unit).vehicleName(unit);
                    if (name != nullptr) {
                        HashFn* const hash =
                            &::nfs::HashString_5cc240;
                        const unsigned vehicleHash = hash(name);
                        const unsigned helicopterHash = hash(Text(NFS_LOCATION_ADDRESS(kHeliText)));
                        if (vehicleHash == helicopterHash) {
                            SpawnPursuitHelicopter(unit);
                        } else {
                            void* const spawned =
                                FindAvailableVehicle(static_cast<const char*>(name));
                            if (spawned != nullptr) {
                                PlaceVehicleInPursuit(unit, spawned);
                            }
                        }
                    }
                }

                if (roadblockCandidate == nullptr) {
                    const int rank = cop::TableOf<cop::ManagedPursuitTable>(unit).priority(unit);
                    if (rank > 0) {
                        roadblockPriority = rank;
                        roadblockCandidate = unit;
                    }
                }

                if (roadblockCandidate == unit &&
                    cop::TableOf<cop::ManagedPursuitTable>(unit).requestState(unit) == 0) {
                    requested = true;
                    RequestRoadblock(unit, update.chosen);
                }
            }

            node = node->next;
        } while (node != pursuits.head);
    }

    if (!requested) {
        roadblockCandidate = nullptr;
        roadblockPriority = 0;
    }

}

void AICopManager::DetachFinishedPursuits(PursuitUpdate& update) {
    auto* const head = update.head;
    // 0x0043ECF3. Everything the ring walk collected, taken apart.
    void* walk = head->next;
    if (walk != head) {
        do {
            void* const unit = reinterpret_cast<void*>(
                static_cast<containers::RingValueNode*>(walk)->value);

            void* const board = &field_2c;
            cop::TableOf<cop::PursuitBoardTable>(board).detach(board, unit);

            void* const owner = cop::TableOf<cop::ManagedPursuitTable>(unit).subject(unit);
            if (static_cast<cop::SubjectView*>(owner)->flag != 0u) {
                void* const seat = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
                    cop::Registry(unit), CodeAddress(kSeatKey));
                if (seat != nullptr) {
                    void* const again = cop::TableOf<cop::ManagedPursuitTable>(unit).subject(unit);
                    cop::TableOf<cop::PursuitSeatTable>(seat).detach(seat, static_cast<cop::SubjectView*>(again)->vehicle);
                }
            }

            DetachPursuitVehicles(unit);

            void* const release = ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(
                cop::Registry(unit), CodeAddress(kReleaseKey));
            if (release != nullptr) {
                cop::TableOf<cop::UpdateReleaseTable>(release).release(release);
            }

            walk = static_cast<containers::RingLinks*>(walk)->next;
        } while (walk != head);
    }

    // 0x0043EDEF.
    if (patrolCandidate != nullptr) {
        ReparentPursuit(update.pivot);
    }

}

void AICopManager::RunPursuitUpdate(void* payload) {
    auto& update = *static_cast<PursuitUpdate*>(payload);
    update.manager->AdvancePursuits(update);
    update.manager->DetachFinishedPursuits(update);
    auto* const head = update.head;
    void* node = head->next;
    head->next = head;
    update.armed = false;
    head->previous = head;
    while (node != head) {
        void* const next = static_cast<containers::RingLinks*>(node)->next;
        memory::PoolFree(node, 12u, nullptr);
        node = next;
    }
    memory::PoolFree(head, 12u, nullptr);
}

void AICopManager::UnwindPursuitUpdate(void* payload) {
    auto& update = *static_cast<PursuitUpdate*>(payload);
    if (update.armed) {
        update.armed = false;
        // Native869520 invokes the already-owned one-state list destructor.
        reinterpret_cast<CopRequestRing*>(&update.completed)->DestroyPursuitStorage();
    }
}

void AICopManager::UpdatePursuits() {
    PursuitUpdate update;
    update.manager = this;
    update.chosen = SurveyPursuitVehicles();
    update.completed.head = static_cast<containers::RingLinks*>(containers::NodeList::CreateSentinel(12u));
    update.completed.size = 0u;
    update.head = update.completed.head;
    update.armed = true;
    platform::RunWithRuntimeCleanup(RunPursuitUpdate, UnwindPursuitUpdate, &update);
}

}  // namespace nfs::ai

namespace nfs::message {
void NFS_THISCALL AICopManager_UpdatePursuits(void* self) {
    static_cast<::nfs::ai::AICopManager*>(self)->UpdatePursuits();
}
}
NFS_BIND_CODE(0x0043e8d0, nfs::message::AICopManager_UpdatePursuits);
NFS_DIAGNOSTIC_CODE(0x0043e8d0, nfs::message::AICopManager_UpdatePursuits);
