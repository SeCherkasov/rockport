#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/audio/original_data/low_rdata.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/turn_units.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/world/original_data/objects.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/transforms/transform.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/sim/creation_registry.h"
#include "game/sim/registered_interface.h"
#include "game/ai/pursuit/roadblock_layout.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_lane_profile.h"
#include "game/world/roads/road_network.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/containers/word_vector.h"
#include "game/sim/random.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::math { void TransformVector_401670(const void*, const void*, void*); }
namespace nfs::sweep06 { long double Distance_4100a0(const float*, const float*); }
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
void NFS_THISCALL VectorFree_42ebb0(void*);
void NFS_THISCALL AppendPointerToVector(Vector*, const unsigned*);
void NFS_THISCALL ReservePointerVector(Vector*, unsigned);
}
namespace nfs::attrib { void* DefaultValuePtr(unsigned); }
namespace nfs::car { void* Create_6816a0(const char*, unsigned); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::message {
unsigned* MUnspawnCop__GetKind(unsigned*);
void* NFS_THISCALL MReqRoadBlock_MReqRoadBlock(void*, unsigned);
}

namespace nfs::ai {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
float Round(long double value) { volatile float result = static_cast<float>(value); return result; }
struct AttributeSourceTable { void* unk_0[4]; cop::Object* instance; };
struct SoundOwnerTable { void* unk_0[13]; cop::Handle* handle; };
struct ClearOwnerTable { void* unk_0[33]; cop::Word* clear; };
using Place = void NFS_THISCALL(void*, const void*, const void*);
using Scenery = void NFS_THISCALL(void*, void*, unsigned);
struct BuiltRoadblockTable {
    void* unk_0; cop::Attach* addCar; Scenery* addScenery;
    void* unk_c[3]; cop::Attach* setTarget; void* unk_1c[9]; Place* place;
};
using SetMatrix = void NFS_THISCALL(void*, const void*, int);
struct SceneryTable { void* unk_0[2]; SetMatrix* setMatrix; };
struct CreationPursuitTable {
    void* unk_0[32]; cop::Attach* attachRoadblock;
    void* unk_84[26]; cop::Notify* finished;
    void* unk_f0[4]; cop::Notify* sceneryPlaced;
};
struct RoadblockCarList { unsigned allocator; void** first; unsigned unk_8; int count; };
static_assert(offsetof(AttributeSourceTable, instance) == 0x10);
static_assert(offsetof(SoundOwnerTable, handle) == 0x34);
static_assert(offsetof(ClearOwnerTable, clear) == 0x84);
static_assert(offsetof(BuiltRoadblockTable, addCar) == 4);
static_assert(offsetof(BuiltRoadblockTable, addScenery) == 8);
static_assert(offsetof(BuiltRoadblockTable, setTarget) == 0x18);
static_assert(offsetof(BuiltRoadblockTable, place) == 0x40);
static_assert(offsetof(SceneryTable, setMatrix) == 8);
static_assert(offsetof(CreationPursuitTable, attachRoadblock) == 0x80);
static_assert(offsetof(CreationPursuitTable, finished) == 0xec);
static_assert(offsetof(CreationPursuitTable, sceneryPlaced) == 0x100);
static_assert(offsetof(RoadblockCarList, first) == 4);
static_assert(offsetof(RoadblockCarList, count) == 0xc);
int CarCount(unsigned* first, unsigned* last) {
    return first != nullptr ? static_cast<int>(reinterpret_cast<unsigned>(last) -
        reinterpret_cast<unsigned>(first)) >> 2 : 0;
}
void AppendCar(stl::Vector& cars, void* car) {
    const auto value = reinterpret_cast<unsigned>(car);
    stl::AppendPointerToVector(&cars, &value);
}
void* CreateRoadblockObject() {
    // The factory forwards the context to AIRoadBlock (43DAB0), whose
    // constructor does not read it. The caller's untouched slot at 43E359
    // does not carry a roadblock parameter.
    return sim::CreationRegistry::CreateActivity(HashString_5cc240("AIRoadBlock"), 0, 0, 0);
}
struct UnspawnCopMessage {
    unsigned kind;
    unsigned channel;
    unsigned length;
    unsigned reserved;
    unsigned handle;
    unsigned action;
};
static_assert(sizeof(UnspawnCopMessage) == 0x18);
using cop::RoadblockPart;
using cop::RoadblockLayout;

}  // namespace

struct AICopManager::RoadblockCreation {
    AICopManager* manager;
    void* target;
    RoadblockCarList* supplied;
    void* instance;
    world::WRoadNav nav;
    stl::Vector cars;
    int stage;
    unsigned char result;
    volatile unsigned spikesWord;
    float position[3], heading[3], near[3], far[3], centre[3];
    float distance, reach, factor;
    int wanted;
    RoadblockLayout* setup;
    void* block;
    alignas(4) unsigned char frame[0x40];
};

bool AICopManager::FindRoadblockSite(RoadblockCreation& p) {
    void* const target = p.target;
    auto& position = p.position;
    auto& heading = p.heading;
    auto& near = p.near;
    auto& far = p.far;
    const auto* const state = static_cast<const cop::SubjectView*>(
        cop::TableOf<cop::PursuitSubjectTable>(target).subject(target));
    void* const owner = state->vehicle;
    if (owner == nullptr) {
        return false;
    }
    using Interface = sim::RegisteredInterface;
    void* const found = stl::SortedFindValue8(
        cop::Registry(owner), Interface::Key<Interface::Kind::Perpetrator>());
    if (found == nullptr) {
        return false;
    }
    p.instance = cop::TableOf<AttributeSourceTable>(found).instance(found);
    if (p.instance == nullptr) {
        return false;
    }
    // Plain word copies here and below (`mov`, not `fld`/`fstp`).
    __builtin_memcpy(heading, state->direction, sizeof heading);
    __builtin_memcpy(position, state->position, sizeof position);

    p.nav.Initialize();
    p.stage = 0;
    p.nav.SetCookieTrail(1);
    world::WRoadNav::SetPathPolicy(&p.nav, 0);
    p.nav.navigationMode = 2;
    world::WRoadNav::InitializeAtPoint(&p.nav, reinterpret_cast<unsigned>(position),
        reinterpret_cast<unsigned>(heading), 0, 0);
    if (p.nav.field_50 == 0) {
        return false;
    }
    p.nav.Advance(std::bit_cast<unsigned>(250.0f), math::vectorConstants.zeroVector, 0);

    // 0x0043DE4F: the segment under the nav and its profile.
    const int side = static_cast<signed char>(p.nav.segmentEnd);
    const WRoadSegment* const segment = world::RoadNetwork::SegmentAt(p.nav.segmentIndex);
    if (segment == nullptr) {
        return false;
    }
    const volatile auto& flags = segment->routeFlags;
    if ((flags & 2u) != 0) {
        return false;
    }
    if ((flags & 1u) != 0) {
        return false;
    }
    const long double length = static_cast<long double>(segment->packedLength) *
        NFS_OBJ(packedRoadSegmentLengthScale, .unitsPerStep);
    if (length < Constant(NFS_AT(rdata_00891184))) {
        return false;
    }
    const auto* const profile = WRoadSegment::ProfileForEnd(segment, side);
    if (profile == nullptr || profile->count == 0) {
        return false;
    }

    // 0x0043DECC: the two lane points and the cop count.
    __builtin_memcpy(far, p.nav.secondLaneEdge, sizeof far);
    __builtin_memcpy(near, p.nav.firstLaneEdge, sizeof near);
    const long double apart =
        ::nfs::sweep06::Distance_4100a0(near, far);
    p.distance = Round(apart);
    const long double padded = apart + Constant(NFS_AT(sharedUnitAndBaseInterface));
    p.reach = Round(padded);
    int band = ::nfs::math::IntegerConversion::ToInt32(padded *
                                           Constant(NFS_AT(sharedFloatQuarter)));
    if (band > 6) {
        band = 6;
    }
    const int kCounts[7] = {2, 2, 3, 3, 4, 4, 5};
    p.wanted = kCounts[band] + 1;

    return true;
}

void AICopManager::GatherRoadblockCars(RoadblockCreation& p) {
    void* const self = this;
    auto* const cops = p.supplied;
    const int count = p.wanted;
    auto size = [&p] { return CarCount(p.cars.first, p.cars.last); };
    if (cops != nullptr) {
        // 0x0043DFB7: the cops of the list.
        void** cursor = cops->first;
        if (cursor != cops->first + cops->count) {
            do {
                void* cop = *cursor;
                if (reinterpret_cast<sim::RegisteredInterface*>(cop)->FindAndPublish(
                        sim::RegisteredInterface::Kind::PursuitAI,
                        reinterpret_cast<void**>(const_cast<unsigned*>(&p.spikesWord))) !=
                    0) {
                    const auto& table = cop::TableOf<ClearOwnerTable>(
                        reinterpret_cast<void*>(p.spikesWord));
                    const unsigned crc = HashString(nullptr);
                    table.clear(reinterpret_cast<void*>(p.spikesWord), crc);
                }
                cop::TableOf<cop::VehicleTable>(cop).reset(cop);
                AppendCar(p.cars, cop);
                ++cursor;
            } while (cursor !=
                     cops->first + cops->count);
        }
    } else if (count > 0) {
        // 0x0043E02F: that many cops by key.
        int left = count;
        do {
            void* cop = AcquireVehicle(
                static_cast<AICopManager*>(self), NFS_OBJ(carVehicleKindHash), 1);
            if (cop != nullptr) {
                cop::TableOf<cop::VehicleTable>(cop).reset(cop);
                AppendCar(p.cars, cop);
            }
        } while (--left != 0);
    }

    // 0x0043E06C: every gathered cop is told to stay.
    for (int index = 0; ; ++index) {
        unsigned* const first = p.cars.first;
        unsigned* const last = p.cars.last;
        if (index >= CarCount(first, last)) break;
        auto item = [first](int i) { return reinterpret_cast<void**>(first)[i]; };
        void* const mover =
            cop::TableOf<cop::VehicleTable>(item(index)).ai(item(index));
        cop::TableOf<cop::VehicleAITable>(mover).reset(mover);
        void* const sound =
            cop::TableOf<cop::VehicleTable>(item(index)).owner(item(index));
        const unsigned channel = HashString_5cc240(
            reinterpret_cast<const char*>(NFS_AT(soundAIFactoryName)));
        const unsigned handle = cop::TableOf<SoundOwnerTable>(sound).handle(sound);
        unsigned kind = 0;
        message::MUnspawnCop__GetKind(&kind);
        UnspawnCopMessage request{kind, channel, sizeof(UnspawnCopMessage), 0, handle, 3};
        ::nfs::frontend::Hermes_Message_Deliver(&request);
    }

    // 0x0043E0E0: the shortfall.
    const int missing = count - size();
    if (missing > 0) {
        int left = missing;
        do {
            void* cop = UnspawnFurthestCop(NFS_OBJ(carVehicleKindHash));
            if (cop != nullptr) {
                AppendCar(p.cars, cop);
            }
        } while (--left != 0);
    }
}

bool AICopManager::ChooseRoadblockLayout(RoadblockCreation& p) {
    void* const target = p.target;
    void* const instance = p.instance;
    const int have = CarCount(p.cars.first, p.cars.last);
    if (have < p.wanted - 1) return false;
    // 0x0043E14F: spikes or not, and the setup.
    const void* limitCell = attrib::GetValuePtr(instance, 0x5a318af6u, 0);
    if (limitCell == nullptr) {
        limitCell = ::nfs::attrib::DefaultValuePtr(4);
    }
    // Native copies the limit word before the random callbacks and only
    // interprets it numerically afterwards (including signalling NaNs).
    unsigned limitBits;
    __builtin_memcpy(&limitBits, limitCell, sizeof limitBits);
    volatile unsigned savedLimit = limitBits;
    auto& random = ::nfs::sim::SimulationRandom::Shared();
    const int draw = random.Next();
    const unsigned currentLimitBits = savedLimit;
    float limit;
    __builtin_memcpy(&limit, &currentLimitBits, sizeof limit);
    *reinterpret_cast<volatile unsigned char*>(&p.spikesWord) = 1;
    if (!(static_cast<long double>(draw) * Constant(NFS_AT(earlySharedFloatHundred)) *
              Constant(NFS_AT(sharedFixed16Unit)) <
          limit)) {
        *reinterpret_cast<volatile unsigned char*>(&p.spikesWord) = 0;
    }
    if (cop::TableOf<cop::PursuitTable>(target).kind(target) == 2) {
        *reinterpret_cast<volatile unsigned char*>(&p.spikesWord) = 0;
    }
    p.setup = RoadblockLayout::Select(p.reach, have, p.spikesWord);
    return p.setup != nullptr;
}

void AICopManager::PlaceRoadblock(RoadblockCreation& p) {
    void* const target = p.target;
    auto& position = p.position;
    auto& near = p.near;
    auto& far = p.far;
    auto* const setup = p.setup;
    const float distance = p.distance, reach = p.reach;
    auto& centre = p.centre;
    auto& factor = p.factor;
    auto& block = p.block;
    auto& frame = p.frame;
    // 0x0043E227: base, direction and centre.
    const long double nearX =
        static_cast<long double>(near[0]) - position[0];
    const long double nearY =
        static_cast<long double>(near[1]) - position[1];
    const long double nearZ =
        static_cast<long double>(near[2]) - position[2];
    const long double nearAway =
        nearX * nearX + nearY * nearY + nearZ * nearZ;
    const long double farX =
        static_cast<long double>(far[0]) - position[0];
    const long double farY =
        static_cast<long double>(far[1]) - position[1];
    const long double farZ =
        static_cast<long double>(far[2]) - position[2];
    const long double farAway = farX * farX + farY * farY + farZ * farZ;
    const float* base;
    long double stepX;
    long double stepY;
    long double stepZ;
    if (nearAway > farAway) {
        base = far;
        stepX = static_cast<long double>(near[0]) - far[0];
        stepY = static_cast<long double>(near[1]) - far[1];
        stepZ = static_cast<long double>(near[2]) - far[2];
    } else {
        base = near;
        stepX = static_cast<long double>(far[0]) - near[0];
        stepY = static_cast<long double>(far[1]) - near[1];
        stepZ = static_cast<long double>(far[2]) - near[2];
    }
    const float roundedZ = Round(stepZ);
    const float scale = Round(
        static_cast<long double>(setup->width) / distance *
        Constant(NFS_AT(earlySharedFloatHalf)));
    const float scaledX = Round(stepX * scale);
    const long double scaledY = stepY * scale;
    const long double scaledZ = static_cast<long double>(roundedZ) * scale;
    centre[0] = Round(scaledX + static_cast<long double>(base[0]));
    centre[1] = Round(scaledY + base[1]);
    centre[2] = Round(scaledZ + base[2]);

    const long double spread =
        static_cast<long double>(reach) / setup->width;
    const float spreadRounded = Round(spread);
    if (!(spread > Constant(NFS_AT(sharedUnitAndBaseInterface)))) {
        factor = Constant(NFS_AT(sharedUnitAndBaseInterface));
    } else if (!(Constant(NFS_AT(rdata_00892ED8)) < spreadRounded)) {
        factor = spreadRounded;
    } else {
        factor = 1.14f;
    }

    void* const handler = CreateRoadblockObject();
    using Interface = sim::RegisteredInterface;
    p.block = stl::SortedFindValue8(
        cop::Registry(handler), Interface::Key<Interface::Kind::RoadBlock>());
    void* const blocks = &field_2c;
    cop::TableOf<cop::PursuitBoardTable>(blocks).adopt(blocks, block);
    cop::TableOf<CreationPursuitTable>(target).attachRoadblock(target, block);
    cop::TableOf<BuiltRoadblockTable>(block).setTarget(block, target);
    cop::TableOf<BuiltRoadblockTable>(block).place(block, centre, p.nav.segmentDirection);
    alignas(4) unsigned char built[0x40];
    ::nfs::CopyWords(frame,
                     ::nfs::math::Matrix4::BuildDirectionFrame(
                         built, p.nav.segmentDirection, nullptr),
                     0x10u);
}

void AICopManager::PlaceRoadblockParts(RoadblockCreation& p) {
    void* const target = p.target;
    auto* const setup = p.setup;
    const float factor = p.factor;
    auto& centre = p.centre;
    void* const block = p.block;
    auto& frame = p.frame;
    alignas(4) unsigned char built[0x40];
    // 0x0043E406: the parts.
    void** next = reinterpret_cast<void**>(p.cars.first);
    RoadblockPart* part = setup->parts;
    for (int index = 0; index < 6; ++index, ++part) {
        const int partKind = part->kind;
        if (partKind == 0) {
            break;
        }
        float offset[3];
        offset[0] = Round(static_cast<long double>(factor) *
                                 part->across);
        offset[1] = 0.0f;
        offset[2] = Round(static_cast<long double>(part->along));
        ::nfs::math::TransformVector_401670(offset, frame, offset);

        const long double angle = static_cast<long double>(
                                      part->angle) *
                                  ::nfs::math::turnUnits.radiansPerTurn;
        float facing[3];
        __builtin_memcpy(facing, p.nav.segmentDirection, sizeof facing);
        const float sine = Round(::nfs::Sine(angle));
        const long double cosine = ::nfs::Cosine(angle);
        const float oldX = facing[0];
        const float oldZ = facing[2];
        const long double rotatedX = oldX * cosine - static_cast<long double>(oldZ) * sine;
        const float newZ =
            Round(oldZ * cosine + static_cast<long double>(oldX) * sine);
        const float newX = Round(rotatedX);
        facing[2] = newZ;
        facing[0] = newX;

        float point[3];
        point[0] = Round(static_cast<long double>(offset[0]) +
                                centre[0]);
        point[1] = Round(static_cast<long double>(offset[1]) +
                                centre[1]);
        point[2] = Round(static_cast<long double>(offset[2]) +
                                centre[2]);

        if (partKind == 1) {
            // 0x0043E712: the next gathered cop moves there.
            void* const cop = *next++;
            cop::TableOf<cop::VehicleTable>(cop).reset(cop);
            void* const mover = cop::TableOf<cop::VehicleTable>(cop).ai(cop);
            cop::TableOf<cop::VehicleAITable>(mover).placeAtPoint(mover, point, facing);
            cop::TableOf<cop::VehicleAITable>(mover).activate(mover);
            cop::TableOf<BuiltRoadblockTable>(block).addCar(block, cop);
            activeCars = static_cast<int>(static_cast<unsigned>(activeCars) + 1u);
            continue;
        }
        if (partKind < 1 || partKind > 3) {
            continue;
        }
        void* scenery;
        if (partKind == 2) {
            scenery = ::nfs::car::Create_6816a0(
                reinterpret_cast<const char*>(NFS_AT(rdata_00892EB8)), 0x9663ad06u);
        } else {
            scenery = ::nfs::car::Create_6816a0(
                reinterpret_cast<const char*>(NFS_AT(rdata_00892EA0)), 0xca89ef8fu);
            const unsigned crc = HashString(
                reinterpret_cast<const char*>(NFS_AT(positionFieldToken)));
            const int across = ::nfs::math::IntegerConversion::ToInt32(
                static_cast<long double>(part->across));
            alignas(4) unsigned char request[0x14];
            void* const made = message::MReqRoadBlock_MReqRoadBlock(
                request, static_cast<unsigned>(across));
            At<unsigned>(made, 0x4u) = crc;
            ::nfs::frontend::Hermes_Message_Deliver(made);
        }
        if (scenery == nullptr) {
            continue;
        }
        // 0x0043E596: on the ground, upright unless the ground faces down.
        float height;
        float normal[3];
        alignas(4) unsigned char placed[0x40];
        void* made;
        if (::nfs::world::WCollisionMgr::HeightAtPoint(
        reinterpret_cast<const float*>(point), &height, normal) !=
            0) {
            if (normal[1] < Constant(NFS_AT(sharedFloatZero))) {
                normal[0] = Round(static_cast<long double>(normal[0]) *
                                         Constant(NFS_AT(earlySharedFloatNegativeOne)));
                normal[1] = Round(static_cast<long double>(normal[1]) *
                                         Constant(NFS_AT(earlySharedFloatNegativeOne)));
                normal[2] = Round(static_cast<long double>(normal[2]) *
                                         Constant(NFS_AT(earlySharedFloatNegativeOne)));
            }
            made = ::nfs::math::Matrix4::BuildDirectionFrame(placed, facing,
                                                              normal);
        } else {
            made = ::nfs::math::Matrix4::BuildDirectionFrame(placed, facing,
                                                              nullptr);
        }
        ::nfs::CopyWords(built, made, 0x10u);
        const unsigned liveKind = static_cast<unsigned>(part->kind);
        cop::TableOf<BuiltRoadblockTable>(block).addScenery(
            block, scenery, (liveKind & 0xffffff00u) | (liveKind == 3 ? 1u : 0u));
        cop::TableOf<CreationPursuitTable>(target).sceneryPlaced(target);
        __builtin_memcpy(built + 0x34u, &point[1], 4);
        __builtin_memcpy(built + 0x30u, &point[0], 4);
        __builtin_memcpy(built + 0x38u, &point[2], 4);
        cop::TableOf<SceneryTable>(scenery).setMatrix(scenery, built, 1);
    }
}

void AICopManager::ReleaseRoadblockPart(void* payload) {
    auto& p = *static_cast<RoadblockCreation*>(payload);
    const int stage = p.stage;
    p.stage = stage - 1;
    if (stage == 1) stl::VectorFree_42ebb0(&p.cars);
    else p.nav.Destroy();
}
void AICopManager::UnwindRoadblockCreation(void* payload) {
    auto& p = *static_cast<RoadblockCreation*>(payload);
    if (p.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseRoadblockPart, UnwindRoadblockCreation, payload);
}
void AICopManager::RunRoadblockCreation(void* payload) {
    auto& p = *static_cast<RoadblockCreation*>(payload);
    auto& manager = *p.manager;
    if (!manager.FindRoadblockSite(p)) return;
    // Native vector has an untouched allocator word before its three pointers.
    p.cars.first = p.cars.last = p.cars.end = nullptr;
    p.stage = 1;
    stl::ReservePointerVector(&p.cars, static_cast<unsigned>(p.wanted));
    manager.GatherRoadblockCars(p);
    if (!manager.ChooseRoadblockLayout(p)) return;
    manager.PlaceRoadblock(p);
    manager.PlaceRoadblockParts(p);
    cop::TableOf<CreationPursuitTable>(p.target).finished(p.target);
    p.stage = 0;
    if (p.cars.first != nullptr)
        memory::FastMem::Global().Free(p.cars.first,
            static_cast<unsigned>(CarCount(p.cars.first, p.cars.end)) << 2, nullptr);
    p.stage = -1;
    p.nav.Destroy();
    p.result = 1;
}
unsigned char AICopManager::CreateRoadblock(void* pursuit, void* cars) {
    RoadblockCreation operation;
    operation.manager = this;
    operation.target = pursuit;
    operation.supplied = static_cast<RoadblockCarList*>(cars);
    operation.stage = -1;
    operation.result = 0;
    // The PursuitAI lookup publishes the full word later reused for the spike byte.
    asm volatile("" : "=m"(operation.spikesWord));
    platform::RunWithRuntimeCleanup(RunRoadblockCreation, UnwindRoadblockCreation, &operation);
    return operation.result;
}
}  // namespace nfs::ai
namespace nfs::message {
unsigned char NFS_THISCALL CreateRoadBlock_43dd30(void* self, void* target,
                                               int, int, void* cars) {
    return static_cast<ai::AICopManager*>(self)->CreateRoadblock(target, cars);
}
}
NFS_BIND_CODE(0x0043dd30, nfs::message::CreateRoadBlock_43dd30);
NFS_DIAGNOSTIC_CODE(0x0043dd30, nfs::message::CreateRoadBlock_43dd30);
