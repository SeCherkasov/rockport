#include "game/race/status/race_publication.h"
#include "game/ai/actions/activity_names.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "game/sim/registered_interface.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/targets/target.h"

#include "game/ai/legacy/groundsupportrequest.h"
#include "game/attrib/legacy/goalfactory.h"
#include "game/memory/legacy/memory.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/object.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::ai { void NFS_THISCALL Construct_409e60(void*); }

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using FloatReader = float NFS_THISCALL(void*);
using Reserve = void NFS_THISCALL(void*, unsigned);
using Plain = void NFS_THISCALL(void*);
using ReleaseStorage = void NFS_THISCALL(void*, void*, unsigned);
struct StorageTable { void* unk_00[2]; ReleaseStorage* release; };
static_assert(offsetof(StorageTable, release) == 8);

struct __attribute__((may_alias)) PursuitWorld {
    unsigned char unk_00[0x1964];
    int volatile mode;
    race::RaceParameters* volatile session;
    void* volatile tuning;
};
static_assert(offsetof(PursuitWorld, mode) == 0x1964);
static_assert(offsetof(PursuitWorld, session) == 0x1968);
static_assert(offsetof(PursuitWorld, tuning) == 0x196c);
PursuitWorld* World() {
    return *reinterpret_cast<PursuitWorld* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
const char* TaskName() { return reinterpret_cast<const char*>(NFS_AT(aiPursuitActivityName)); }
void StoreBits(volatile float& field, unsigned bits) {
    *reinterpret_cast<volatile Word*>(&field) = bits;
}

// Borrow the proven float-return entry's physical ST0 until the native FSTP32.
long double __attribute__((force_align_arg_pointer, noipa)) ReadWideFloat(
    FloatReader* reader, void* receiver) {
    long double result;
    asm volatile("call *%[reader]"
        : "=t"(result), "+c"(receiver)
        : [reader] "r"(reader)
        : "eax", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
void StoreWide(volatile float& field, long double value) {
    asm volatile("fstps %0" : "=m"(field) : "t"(value) : "memory", "st");
}
bool __attribute__((force_align_arg_pointer, noipa)) ReadBelowMaximum(
    race::RaceParameters* session, const volatile float& maximum) {
    unsigned short status;
    FloatReader* const reader = CodeAt<FloatReader>(0x005fc2c0u);
    asm volatile("call *%[reader]\n\tfcomps %[maximum]\n\tfnstsw %%ax"
        : "=&a"(status), "+c"(session)
        : [reader] "r"(reader), [maximum] "m"(maximum)
        : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return (status & 0x0500u) == 0x0100u;
}
void StoreTuning(volatile float& field, void* tuning, unsigned entry, unsigned fallback) {
    if (tuning != nullptr) StoreWide(field, ReadWideFloat(CodeAt<FloatReader>(entry), tuning));
    else StoreBits(field, fallback);
}
}  // namespace

void AIPursuit::InitializePursuitPrefix() {
    auto* const fields = static_cast<volatile AIPursuit*>(this);
    auto* const object = reinterpret_cast<sim::SimObject*>(this);
    sim::RegisteredInterface::InitializePursuit(
        reinterpret_cast<sim::RegisteredInterface*>(&field_48), &object->interfaceRegistry);
    RestoreInitializationTables();
    fields->vehicles = nullptr;
    fields->vehicleCapacity = 0u;
    fields->vehicleCount = 0u;
    fields->vehicleStorageTable = dispatch::CopManagerAndVehicleStorage::At<>();
    fields->target = nullptr;
    fields->formationDefinition = nullptr;
    fields->pendingAttachment = nullptr;
    contingent.first = nullptr;
    contingent.last = nullptr;
    contingent.capacity = nullptr;
    fields->pursuitGateStartTick = 0;
    StoreBits(fields->bustProgress, 0u);
    StoreBits(fields->bustProgressStep, 0u);
    StoreBits(fields->timeSinceBusted, 0u);
    fields->primaryRoadblockGate = 0;
    fields->secondaryRoadblockGate = 0;
    fields->destroyedVehicleNameKey = 0u;
}

void AIPursuit::InitializeSupportDefaults() {
    auto* const fields = static_cast<volatile AIPursuit*>(this);
    fields->safehouseEntryBlendBits = 0u;
    StoreBits(fields->cooldownRemaining, 0u);
    StoreBits(fields->cooldownTime, 0x42700000u);
    // +150 is still unknown storage adjoining the established cooldown word.
    *reinterpret_cast<volatile Word*>(fields->pad_14c + 4u) = 0u;
    fields->engagedVehicleCount = 0;
    StoreBits(fields->escapeBias, 0u);
    fields->groundSupportEnabled = 1;
    StoreBits(fields->hiddenTime, 0u);
    StoreBits(fields->timeSinceSeen, 0xc0a00000u);
    fields->attachmentLimit = 0u;
    fields->attachedVehicleCount = 0u;
    fields->destroyedVehicleCount = 0u;
    fields->engagementAllowance = 0;
    fields->engagementBuffer = 0;
    fields->withdrawnVehicleCount = 0u;
    fields->localVehicleCount = 0u;
    fields->field_19c = 0u;
    fields->field_1a0 = 0u;
    fields->damagedCopCount = 0u;
    fields->requestedVehicleDemand = 0u;
    fields->crossVehicleState = 0u;
    fields->field_1b0 = 0u;
    fields->field_1b4 = 0u;
    fields->alternateAttachmentDelay = 0;
    fields->propertyDamageTotal = 0;
    fields->propertyDamageCount = 0;
    fields->field_1c4 = 0u;
    fields->field_1c8 = 0u;
    fields->otherVehicleCount = 0u;
    fields->specialVehicleCount = 0u;
    fields->participatingVehicleCount = 0u;
    fields->roadblockChanceReady = 0;
    reinterpret_cast<GroundSupportRequest*>(&field_1dc)->Initialize();
}

void AIPursuit::InitializeTaskStorage() {
    auto* const fields = static_cast<volatile AIPursuit*>(this);
    fields->pursuitEndReason = 0u;
    StoreBits(fields->withdrawalCountdown, 0u);
    fields->safehouseEntryRequested = 0;
    auto* const object = reinterpret_cast<sim::SimObject*>(this);
    unsigned key = Named<unsigned(const char*)>(&::nfs::HashString)(TaskName());
    fields->pursuitTask = reinterpret_cast<unsigned>(object->AddTask(&key, 0x3e800000u, 0u, 1u));
    key = Named<unsigned(const char*)>(&::nfs::HashString)(TaskName());
    void* const cooldown = object->AddTask(&key, 0x3f800000u, 0u, 1u);
    (void)fields->pursuitTask;
    fields->cooldownTask = reinterpret_cast<unsigned>(cooldown);
    if (static_cast<int>(fields->vehicleCount) > 0) fields->vehicleCount = 0u;
    void* const first = fields->vehicles;
    if (first != nullptr) {
        const unsigned capacity = fields->vehicleCapacity;
        const auto* const table = reinterpret_cast<StorageTable*>(fields->vehicleStorageTable);
        table->release(pad_5c, first, capacity);
        fields->vehicles = nullptr;
        fields->vehicleCapacity = 0u;
        fields->vehicleCount = 0u;
    }
    CodeAt<Reserve>(0x0041ae90u)(pad_5c, 0x14u);
    fields->heavySupportDelayBits = 0u;
    StoreBits(fields->roadblockDistance, 0u);
    fields->nearestRoadblockVehicle = nullptr;
    void* const block = memory::PoolAlloc(0x40u, nullptr);
    void* const made = block != nullptr
        ? AITarget::Initialize(static_cast<AITarget*>(block), nullptr) : nullptr;
    fields->target = made;
    Named<Plain>(&::nfs::ai::Construct_409e60)(made);
    StoreBits(fields->lastKnownLocation[0], 0u);
    StoreBits(fields->lastKnownLocation[1], 0u);
    StoreBits(fields->formationTightening, 0u);
    StoreBits(fields->formationElapsed, 0xbf800000u);
    StoreBits(fields->roadblockElapsedTime, 0u);
    fields->circleAssigned = 0;
    fields->formationSelectionCounter = 0;
    StoreBits(fields->lastKnownLocation[2], 0u);
    CodeAt<Reserve>(0x00438430u)(&contingent, 5u);
    fields->statisticsEnabled = 0;
}

void AIPursuit::InitializeHeatRange() {
    auto* const fields = static_cast<volatile AIPursuit*>(this);
    PursuitWorld* const world = World();
    race::RaceParameters* const session = world->session;
    if (session != nullptr && world->mode == 2) {
        if (session->Read<unsigned char>(0x4393f69bu) != 0) {
            StoreBits(fields->maximumHeat, 0x40c00000u);
            StoreBits(fields->minimumHeat, 0x40c00000u);
            return;
        }
        StoreTuning(fields->minimumHeat, World()->tuning, 0x005dcee0u, 0u);
        StoreTuning(fields->maximumHeat, World()->tuning, 0x005dcf00u, 0x41200000u);
        return;
    }
    PursuitWorld* base = world;
    if (world->mode == 0) {
        if (session == nullptr || session->RaceType() != 8) {
            StoreBits(fields->minimumHeat, 0x3f800000u);
            StoreBits(fields->maximumHeat, 0x40a00000u);
            return;
        }
        base = World();
    }
    StoreTuning(fields->minimumHeat, base->tuning, 0x005dcee0u, 0u);
    StoreTuning(fields->maximumHeat, World()->tuning, 0x005dcf00u, 0x41200000u);
    StoreTuning(fields->heatRangeThird, World()->tuning, 0x005dcf20u, 0x3f800000u);
    PursuitWorld* holder = World();
    if (holder != nullptr) {
        race::RaceParameters* const live = holder->session;
        if (live != nullptr) {
            if (live->Read<unsigned char>(0x45f2ad6cu) != 0) {
                StoreWide(fields->minimumHeat, live->ForceHeatLevel());
                const long double tail = ReadWideFloat(CodeAt<FloatReader>(0x005fc440u), live);
                StoreBits(fields->heatRangeThird, 0x3f800000u);
                StoreWide(fields->maximumHeat, tail);
                return;
            }
            holder = World();
        }
    }
    // The native null-world path also reaches this dereference; no new guard.
    race::RaceParameters* const last = Opaque(holder)->session;
    if (last != nullptr && ReadBelowMaximum(last, fields->maximumHeat))
        StoreWide(fields->maximumHeat, ReadWideFloat(CodeAt<FloatReader>(0x005fc2c0u), last));
}

void AIPursuit::InitializePursuitGoal() {
    auto* const fields = static_cast<volatile AIPursuit*>(this);
    fields->damageAttributeIndex = 0;
    fields->formationDelay = 0;
    fields->formationKind = 7;
    Named<void NFS_THISCALL(void*, void*)>(&::nfs::attrib::RemakeGoalByKind_440330)(this, nullptr);
    fields->attachmentSettings[0] = 0u;
    fields->attachmentSettings[1] = 0x41200000u;
    fields->cooldownTaskActive = 0;
    fields->firstVehiclePending = 0;
    fields->destructionResetDelayBits = 0u;
    fields->destructionStreak = 1u;
    fields->destructionMultiplier = 0u;
    fields->destroyedVehicleNameKey = Named<unsigned(const char*)>(&::nfs::HashString)(nullptr);
    fields->bustedMeterDelayed = 0;
    StoreBits(fields->bustedMeterDelay, 0u);
    fields->supportRetryBits = 0x41200000u;
    fields->leaderThresholdSeen = 0;
    reinterpret_cast<GroundSupportRequest*>(&field_1dc)->Reset();
    fields->targetPositionX = 0u;
    fields->targetPositionY = 0u;
    fields->targetPositionZ = 0u;
    StoreBits(fields->jerkLevel, 0u);
    fields->circleThresholdOverride = 0;
    fields->roadblockAttachmentCount = 0;
    StoreBits(fields->jerkDistance, 0x447a0000u);
    StoreBits(fields->nearestVehicleDistance, 0x47c35000u);
}

struct AIPursuit::Creation {
    AIPursuit* storage;
    void* result;
    volatile bool held;
};
void AIPursuit::CreateParts(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    creation.storage = static_cast<AIPursuit*>(memory::PoolAlloc(0x28cu, nullptr));
    creation.held = true;
    if (creation.storage != nullptr) {
        AIPursuit* const built = creation.storage->Initialize();
        if (built != nullptr)
            creation.result = reinterpret_cast<void*>(reinterpret_cast<unsigned>(built) + 0x2cu);
    }
    creation.held = false;
}
void AIPursuit::ReleaseCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.held) {
        creation.held = false;
        ::nfs::memory::FastMem::ReleaseBlock(creation.storage, 0x28cu);
    }
}
void* AIPursuit::Create(unsigned, unsigned, unsigned) {
    Creation creation{nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(CreateParts, ReleaseCreation, &creation);
    return creation.result;
}

void* NFS_THISCALL AIPursuit_Initialize(void* self, unsigned, unsigned, unsigned, unsigned) {
    return static_cast<AIPursuit*>(self)->Initialize();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00442d00, nfs::ai::AIPursuit_Initialize);
NFS_DIAGNOSTIC_CODE(0x00442d00, nfs::ai::AIPursuit_Initialize);
NFS_BIND_CODE(0x00443270, nfs::ai::AIPursuit::Create);
NFS_DIAGNOSTIC_CODE(0x00443270, nfs::ai::AIPursuit::Create);
