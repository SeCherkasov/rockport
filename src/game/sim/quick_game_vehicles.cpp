#include "game/sim/quick_game_computation.h"
#include "game/math/calculation.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/scalar/scalar_selection.h"
#include <bit>

#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/garage/state_storage.h"
#include "game/world/triggers/world_publication.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "core/hash.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/database/frontend_database.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/race/database/race_database.h"
#include "game/sim/interface_registry.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "game/sim/quick_game.h"
#include "game/sim/creation_registry.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/vehicle/junkman_tuning_application.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Reset_581c20(void* self);
using Reset_581c20Fn = void* NFS_THISCALL(void* self);
}  // namespace nfs::frontend

namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::math {
float Larger(float left, float right);
void NFS_THISCALL PublishClampedTriple(void* self, float value);
}  // namespace nfs::math
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::str {
unsigned HashUpper(const char* text);
}  // namespace nfs::str
namespace nfs::world {
void* FindPresetCar_748130(unsigned key);
}  // namespace nfs::world

namespace nfs::sim {
namespace {

template <class T>
T volatile& At(void* base, unsigned offset) {
    return *reinterpret_cast<T volatile*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
T volatile& Global(unsigned address) {
    return *reinterpret_cast<T volatile*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

void* Shift(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0x0u), offset);
}

void CopyWord(void* destination, const void* source) {
    unsigned word;
    __builtin_memcpy(&word, source, sizeof word);
    __builtin_memcpy(destination, &word, sizeof word);
}

constexpr unsigned kBlockWords = 0x66u;
constexpr unsigned kBlockSize = 0x198u;

struct __attribute__((may_alias)) VehicleRateRecord {
    unsigned volatile words[3];

};

struct VehicleSpec;

struct RateCacheAdmission {
    VehicleSpec* self;
    const VehicleRateRecord* const volatile* recordCell;
    ::nfs::attrib::CollectionHandle handle;
    bool volatile armed;
};

struct VehicleSpec {
    unsigned volatile name;                 // +0x00
    unsigned volatile flags;                // +0x04
    void* volatile block;                   // +0x08
    unsigned volatile extra;                // +0x0c
    unsigned char blockStorage[kBlockSize];  // +0x10
    unsigned volatile tail[3];              // +0x1a8

    unsigned Initialize(bool rival);
    void SelectPlayer(float& scale);
    void SelectRival();
    void ApplyRate(unsigned volatile* rateCell);
    static void __attribute__((naked)) NFS_THISCALL AdmitRate(
        VehicleSpec* self, unsigned rawRate);
    static void ApplyRateArguments(VehicleSpec* self, unsigned volatile* rateCell);
    void BindRateCollection(::nfs::attrib::CollectionHandle& handle);
    void PublishRateCache(const VehicleRateRecord* record, unsigned char applied);
    static void __attribute__((naked)) NFS_THISCALL CacheRate(
        VehicleSpec* self, const VehicleRateRecord* record);
    static void CacheRateArguments(
        VehicleSpec* self, const VehicleRateRecord* const volatile* recordCell);
    static void CompleteRateCache(void* payload);
    static void ReleaseRateCacheOnUnwind(void* payload);
};

struct VehicleRequest {
    unsigned type;         // +0x00
    unsigned kind;         // +0x04
    void* self;            // +0x08
    unsigned untouched;    // +0x0c, neither written nor read
    unsigned ownerKind;   // +0x10
    unsigned name;         // +0x14
    const float* spawn;    // +0x18
    const float* place;    // +0x1c
    void* block;           // +0x20
    void* owner;           // +0x24
    unsigned extra;        // +0x28
    unsigned flags;        // +0x2c

    void Initialize(unsigned nameValue, unsigned extraValue, void* blockValue,
                    unsigned flagValue, void* ownerValue, const float* heading,
                    const float* position);
};

constexpr auto kPVehicle = NFS_DATA_LOCATION(pVehicleFactoryName);  // "PVehicle"

constexpr unsigned kVehicleParams = 0xa6b47facu;

constexpr unsigned kBoundKey = 0x004037e0u;

constexpr auto kOriginGate = NFS_DATA_LOCATION(publishedWorldState);  // holds a pointer
constexpr auto kNamedCar = NFS_DATA_LOCATION(bss_00926064);
constexpr auto kNamedRate = NFS_DATA_LOCATION(bss_00926078);  // a float, moved as a word
constexpr auto kSession = [] { return ::nfs::race::PublishedRaceDatabase::Address(); };    // holds a pointer
constexpr auto kProfile = NFS_DATA_LOCATION(bss_0091CF90);    // holds a pointer
constexpr auto kRivalOn = NFS_DATA_LOCATION(bss_00988E04);
constexpr auto kQuiet = NFS_DATA_LOCATION(publishedGarageRideFlag);      // a byte
constexpr auto kHandlers = NFS_DATA_LOCATION(bss_0092C66C);
constexpr auto kOwnerCount = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset); };
constexpr auto kOwnerList = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset); };

using GroundFn = unsigned char NFS_STDCALL(const float*, float*, void*);
using HashFn = unsigned(const char*);
using HashUpperFn = unsigned(const char*);
using FindCarFn = void*(unsigned);
using MaxFn = float(float, float);
using FreeFn = void(void*);
using TypeNameFn = void(void*);
using HandlerFn = void*(unsigned, unsigned, void*);
using HoldFn = void NFS_THISCALL(void*, void*);
using ScaleFn = void NFS_THISCALL(void*, float);


void VehicleSpec::ApplyRate(unsigned volatile* rateCell) {
    VehicleRateRecord record;
    if (!BuildQuickGameRate(rateCell, record.words)) return;
    VehicleSpec::CacheRate(this, &record);
}

void VehicleSpec::ApplyRateArguments(VehicleSpec* self,
                                      unsigned volatile* rateCell) {
    self->ApplyRate(rateCell);
}

void __attribute__((naked)) NFS_THISCALL VehicleSpec::AdmitRate(
    VehicleSpec*, unsigned) {
    // 6F2800: borrow incoming S+4 through both comparison and raw reload.
    __asm__ volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                     "call %P0\n\taddl $8,%%esp\n\tret $4"
                     : : "i"(&VehicleSpec::ApplyRateArguments));
}

void VehicleSpec::BindRateCollection(::nfs::attrib::CollectionHandle& handle) {
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(&handle, name);
}

void VehicleSpec::PublishRateCache(const VehicleRateRecord* record,
                                  unsigned char applied) {
    if (applied != 0u) {
        tail[0] = record->words[0];
        __asm__ volatile("" : : : "memory");
        tail[1] = record->words[1];
        __asm__ volatile("" : : : "memory");
        tail[2] = record->words[2];
        __asm__ volatile("" : : : "memory");
        extra = reinterpret_cast<unsigned>(&tail[0]);
    } else {
        extra = 0u;
    }
}

void VehicleSpec::CompleteRateCache(void* payload) {
    auto& admission = *static_cast<RateCacheAdmission*>(payload);
    VehicleSpec* const self = admission.self;
    const VehicleRateRecord* const volatile* const recordCell = admission.recordCell;
    self->BindRateCollection(admission.handle);
    // Bind may write the caller's cell; retain its pointer only afterwards.
    const VehicleRateRecord* const record = *recordCell;
    __asm__ volatile("" : : : "memory");
    admission.armed = true;
    const unsigned char applied =
        ::nfs::attrib::JunkmanTuningApplication::Apply(&admission.handle, record);
    self->PublishRateCache(record, applied);
    admission.armed = false;
    admission.handle.Release();
}

void VehicleSpec::ReleaseRateCacheOnUnwind(void* payload) {
    auto& admission = *static_cast<RateCacheAdmission*>(payload);
    if (admission.armed) {
        admission.armed = false;
        admission.handle.Release();
    }
}

void VehicleSpec::CacheRateArguments(
    VehicleSpec* self, const VehicleRateRecord* const volatile* recordCell) {
    RateCacheAdmission admission;
    admission.self = self;
    admission.recordCell = recordCell;
    admission.armed = false;
    ::nfs::platform::RunWithRuntimeCleanup(
        &VehicleSpec::CompleteRateCache, &VehicleSpec::ReleaseRateCacheOnUnwind,
        &admission);
}

void __attribute__((naked)) NFS_THISCALL VehicleSpec::CacheRate(
    VehicleSpec*, const VehicleRateRecord*) {
    // 6EEE80 reads incoming S+4 only after Bind, then holds that pointer.
    __asm__ volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                     "call %P0\n\taddl $8,%%esp\n\tret $4"
                     : : "i"(&VehicleSpec::CacheRateArguments));
}

unsigned VehicleSpec::Initialize(bool rival) {
    name = 0u;
    flags = 0xbu;
    block = nullptr;
    extra = 0u;
    Named<frontend::Reset_581c20Fn>(&frontend::Reset_581c20)(blockStorage);
    const unsigned selected = rival ? Global<unsigned>(NFS_LOCATION_ADDRESS(kRivalOn))
                                    : Global<unsigned>(NFS_LOCATION_ADDRESS(kNamedCar));
    tail[0] = 0u;
    tail[1] = 0u;
    tail[2] = 0u;
    if (rival) flags = 0xbu;
    return selected;
}

void VehicleSpec::SelectPlayer(float& scale) {
    VehicleSpec* const spec = this;
    if (Initialize(false) != 0u) {
        const char* const named = ::nfs::race::RuntimeLaunchOptions::Current().playerCarName;
        if (named != nullptr && *named != '\0') {
            const unsigned selectedName =
                ::nfs::Named<HashFn>(&::nfs::HashString)(named);
            const unsigned rawRate = Global<unsigned>(NFS_LOCATION_ADDRESS(kNamedRate));
            __asm__ volatile("" : : : "memory");
            spec->name = selectedName;
            VehicleSpec::AdmitRate(spec, rawRate);
            return;
        }
    }

    const auto* const startupRace = ::nfs::race::RaceDatabase::ReadStartupRace(
        Global<::nfs::race::RaceDatabase*>(NFS_LOCATION_ADDRESS(kSession)));
    if (startupRace != nullptr) {
        const auto* const name =
            reinterpret_cast<const char*>(startupRace->Read<unsigned>(0xc0eeb909u));
        if (name != nullptr && *name != '\0') {
            void* const record = ::nfs::Named<FindCarFn>(&::nfs::world::FindPresetCar_748130)(
                ::nfs::Named<HashUpperFn>(&::nfs::str::HashUpper)(name));
            if (record != nullptr) {
                const unsigned oldFlags = spec->flags;
                const unsigned presetName = At<unsigned>(record, 0x50u);
                spec->name = presetName;
                spec->flags = oldFlags | 0x10u;

                unsigned char scratch[kBlockSize];
                ::nfs::Named<::nfs::frontend::Reset_581c20Fn>(&::nfs::frontend::Reset_581c20)(scratch);
                ::nfs::frontend::FECustomizationRecord::ResolveIdTable(
                    reinterpret_cast<::nfs::frontend::FECustomizationRecord*>(scratch), record);
                ::nfs::CopyWords(spec->blockStorage, scratch, kBlockWords);
                spec->block = spec->blockStorage;

                volatile float roundedRate = startupRace->Read<float>(0xfb42c0b9u);
                using RawRateWord = unsigned __attribute__((may_alias));
                const unsigned rawRate =
                    *reinterpret_cast<const volatile RawRateWord*>(&roundedRate);
                VehicleSpec::AdmitRate(spec, rawRate);
            }
        }
    }

    if (spec->name != 0u) {
        return;
    }

    using ::nfs::frontend::cFrontendDatabase;
    using ::nfs::frontend::FEPlayerCarDB;
    auto* const raceSettingsDatabase = cFrontendDatabase::Current();
    unsigned choice = raceSettingsDatabase->ActiveRaceSettings().SelectedCarKey();

    const volatile auto* const modeDatabase = cFrontendDatabase::Current();
    if (modeDatabase->UsesCareerCar()) {
        const auto* const profile = modeDatabase->userProfile;
        choice = profile->career.SelectedCarKey();
        const auto& garage = profile->carDatabase;
        const volatile auto* const slot = garage.RecordByIndex(
            static_cast<int>(profile->career.SelectedCarKey()));
        if (slot != nullptr) {
            const auto* const car = garage.CareerRowByIndex(slot->careerIndex);
            if (car != nullptr) {
                volatile float rating = ::nfs::frontend::ReadVehicleHeat(car);
                volatile float rounded =
                    ::nfs::Named<MaxFn>(&::nfs::math::Larger)(1.0f, rating);
                scale = rounded;
            }
        }
    }

    const volatile auto* const carDatabase = cFrontendDatabase::Current();
    const auto& garage = carDatabase->userProfile->carDatabase;
    const volatile auto* const slot = FEPlayerCarDB::LookupRecord(&garage, choice);
    spec->name = slot->VehicleCollectionKey();

    const auto* const held = FEPlayerCarDB::WideRowByIndex(&garage, slot->wideIndex);
    if (held != nullptr) {
        ::nfs::CopyWords(spec->blockStorage, held, kBlockWords);
        spec->block = spec->blockStorage;
    }
}

void VehicleSpec::SelectRival() {
    VehicleSpec* const spec = this;
    if (Initialize(true) != 1u) {
        return;
    }

    if (Global<unsigned>(NFS_LOCATION_ADDRESS(kNamedCar)) != 0u) {
        spec->name = ::nfs::Named<HashFn>(&::nfs::HashString)(
            ::nfs::race::RuntimeLaunchOptions::Current().rivalCarName);
        return;
    }

    void* const profile = Global<void*>(NFS_LOCATION_ADDRESS(kProfile));
    spec->name = ::nfs::Named<HashFn>(&::nfs::HashString)(
        static_cast<const char*>(Shift(profile, 0x470u)));

    void* const freshProfile = Global<void*>(NFS_LOCATION_ADDRESS(kProfile));
    void* const held = At<void*>(freshProfile, 0x46cu);
    if (held != nullptr) {
        ::nfs::CopyWords(spec->blockStorage, held, kBlockWords);
        spec->block = spec->blockStorage;
        ::nfs::Named<FreeFn>(&::nfs::memory::HeapFree)(At<void*>(freshProfile, 0x46cu));
    }
}

void VehicleRequest::Initialize(unsigned nameValue, unsigned extraValue,
                                void* blockValue, unsigned flagValue,
                                void* ownerValue, const float* heading,
                                const float* position) {
    CodeAt<TypeNameFn>(0x004040f0u)(this);
    self = this;
    name = nameValue;
    extra = extraValue;
    kind = kVehicleParams;
    ownerKind = 0u;
    spawn = heading;
    place = position;
    block = blockValue;
    owner = ownerValue;
    flags = flagValue;
}

static_assert(offsetof(VehicleSpec, blockStorage) == 0x10);
static_assert(offsetof(VehicleSpec, tail) == 0x1a8);
static_assert(sizeof(VehicleRequest) == 0x30);
static_assert(offsetof(VehicleRequest, block) == 0x20);

NFS_BIND_CODE(0x006f2800, VehicleSpec::AdmitRate);
NFS_DIAGNOSTIC_CODE(0x006f2800, VehicleSpec::AdmitRate);
NFS_BIND_CODE(0x006eee80, VehicleSpec::CacheRate);
NFS_DIAGNOSTIC_CODE(0x006eee80, VehicleSpec::CacheRate);

}  // namespace

void QuickGame::CreateCars(const float* where) {
    const float* const heading = spawnHeading;

    float place[3];
    float spawn[3];
    CopyQuickGameSpawn(where, heading, place, spawn);

    if (At<unsigned>(Global<void*>(NFS_LOCATION_ADDRESS(kOriginGate)), 0x14u) == 0u) {
        CopyWord(&place[0], &::nfs::math::vectorConstants.zeroVector[0]);
        CopyWord(&place[1], &::nfs::math::vectorConstants.zeroVector[1]);
        CopyWord(&place[2], &::nfs::math::vectorConstants.zeroVector[2]);
    }

    float ground = 0.0f;
    if (::nfs::CodeAt<GroundFn>(0x007897c0u)(place, &ground, nullptr) != 0) {
        LiftQuickGameSpawn(place, ground);
    }

    float scale = 1.0f;  // 0x006F484A
    VehicleSpec first;
    first.SelectPlayer(scale);

    VehicleSpec second;
    second.SelectRival();

    const unsigned firstName = first.name;
    const unsigned firstExtra = first.extra;
    void* const firstBlock = first.block;
    const unsigned firstFlags = first.flags;
    void* const owner = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x58u);
    Global<unsigned char>(NFS_LOCATION_ADDRESS(kQuiet)) = 0u;

    VehicleRequest request;
    request.Initialize(firstName, firstExtra, firstBlock, firstFlags, owner, spawn, place);
    const unsigned requestType = request.type;

    const unsigned wanted =
        ::nfs::HashString_5cc240(Text(NFS_LOCATION_ADDRESS(kPVehicle)));

    void* made = nullptr;
    for (unsigned char* node = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kHandlers));
         node != nullptr; node = At<unsigned char*>(node, 0x8u)) {
        if (At<unsigned>(node, 0x0u) == wanted) {
            made = At<HandlerFn*>(node, 0x4u)(requestType, kVehicleParams, &request);
            break;
        }
    }

    void* const player = ::nfs::Opaque(made);
    void* const holder = Global<unsigned>(NFS_LOCATION_ADDRESS(kOwnerCount)) != 0u
                             ? *Global<void**>(NFS_LOCATION_ADDRESS(kOwnerList))
                             : nullptr;
    Slot<HoldFn>(player, 0xcu)(player, holder);

    void* const bound = static_cast<InterfaceRegistry*>(At<void*>(player, 0x4u))->Find(CodeAddress(kBoundKey));
    if (bound != nullptr) {
        Slot<ScaleFn>(bound, 0x8u)(bound, scale);
    }

    const unsigned secondName = second.name;
    if (secondName == 0u) {
        return;
    }
    const unsigned secondExtra = second.extra;
    void* const secondBlock = second.block;
    const unsigned secondFlags = second.flags;

    OffsetQuickGameRival(place, spawn);

    request.Initialize(secondName, secondExtra, secondBlock, secondFlags, owner, spawn, place);
    const unsigned rivalRequestType = request.type;

    void* const rival = CreationRegistry::CreateObject(
        ::nfs::HashString_5cc240(Text(NFS_LOCATION_ADDRESS(kPVehicle))), rivalRequestType,
        kVehicleParams, &request);

    const unsigned count = Global<unsigned>(NFS_LOCATION_ADDRESS(kOwnerCount));
    void* const last =
        count != 0u ? Global<void**>(NFS_LOCATION_ADDRESS(kOwnerList))[count - 1u] : nullptr;
    Slot<HoldFn>(rival, 0xcu)(rival, last);
}

}  // namespace nfs::sim

#endif

namespace nfs::sim {
void CopyQuickGameSpawn(const float* position, const float* heading,
                        float* place, float* spawn) {
    // Keep the six individual word moves and their order for aliased buffers.
    using Word = unsigned __attribute__((may_alias));
    auto* const target = reinterpret_cast<Word*>(place);
    const auto* const source = reinterpret_cast<const Word*>(position);
    target[0] = source[0];
    target[1] = source[1];
    target[2] = source[2];
    auto* const direction = reinterpret_cast<Word*>(spawn);
    const auto* const input = reinterpret_cast<const Word*>(heading);
    direction[0] = input[0];
    direction[1] = input[1];
    direction[2] = input[2];
}

void LiftQuickGameSpawn(float* place, float ground) {
    math::WithPrecision([&]<class Real>() {
        volatile float rounded = static_cast<Real>(ground) + Real(1);
        place[1] = rounded;
    });
}

void OffsetQuickGameRival(float* place, const float* spawn) {
    math::WithPrecision([&]<class Real>() {
        // No F32 boundary between the multiply and add in the original.
        for (unsigned axis = 0; axis != 3; ++axis) {
            volatile float rounded = static_cast<Real>(spawn[axis]) * Real(5) + place[axis];
            place[axis] = rounded;
        }
    });
}

void CopyQuickGameStreamingPosition(const float* position, unsigned* where) {
#if defined(__i386__)
    asm volatile("movl 8(%1),%%eax\n\tflds (%1)\n\tmovl 4(%1),%%edx\n\tfchs\n\t"
                 "movl %%eax,(%0)\n\tfstps 4(%0)\n\tmovl %%edx,8(%0)"
                 :: "r"(where), "r"(position)
                 : "eax", "edx", "memory", "st");
#else
    using Word = unsigned __attribute__((may_alias));
    const auto* const words = reinterpret_cast<const volatile Word*>(position);
    const unsigned z = words[2];
    // The conversion performs the original arithmetic load of X, including
    // quieting an SNaN. Y and Z travel as raw words without FP operations.
    volatile double x = static_cast<const volatile float&>(position[0]);
    const unsigned y = words[1];
    where[0] = z;
    volatile float negativeX = -x;
    where[1] = std::bit_cast<unsigned>(static_cast<float>(negativeX));
    where[2] = y;
#endif
}

bool QuickGamePositiveRate(const unsigned volatile* rateCell) {
#if defined(__i386__)
    unsigned short status;
    const volatile float zero = 0.0f;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(*rateCell), "m"(zero)
                 : "st", "memory");
    return (status & 0x4100u) == 0u;
#else
    return math::Larger(std::bit_cast<float>(*rateCell), 0.0f) > 0.0f;
#endif
}

bool BuildQuickGameRate(const unsigned volatile* rateCell,
                        unsigned volatile* tripleWords) {
    if (!QuickGamePositiveRate(rateCell)) return false;
    // Admission compares before reloading the raw word passed to the clamp.
    const unsigned raw = *rateCell;
    tripleWords[0] = 0;
    tripleWords[1] = 0;
    tripleWords[2] = 0;
    math::PublishClampedTriple(const_cast<unsigned*>(tripleWords), std::bit_cast<float>(raw));
    return true;
}
}  // namespace nfs::sim
