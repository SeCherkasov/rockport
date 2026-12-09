#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/sim/object_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/ai/pursuit/aiperpvehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/ai/pursuit/catch_up_application.h"
#include "game/race/status/race_status.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"
#include "game/world/original_data/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::sweep06 { void* NFS_THISCALL UCrc32_UCrc32(void*, const char*); }
namespace nfs::message { void* NFS_THISCALL MForcePursuitStart_MForcePursuitStart(void*, unsigned); }
namespace nfs::world { void* NFS_THISCALL TrackPathManager_FindZone(void*, const float*, int, void*); }
namespace nfs::ai {
long double NFS_THISCALL FindAvgComplete_Result(const void*);
void NFS_THISCALL AIPerpVehicle_Update(void*, unsigned);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Constant(unsigned address) { return Global<const float>(address); }
void* Tracker(AIPerpVehicle* self) { return &self->field_758; }
unsigned ReadRaw(const volatile unsigned& cell) {
    unsigned word;
    asm volatile("movl %[cell], %[word]" : [word] "=r"(word) : [cell] "m"(cell) : "memory");
    return word;
}
unsigned char CatchUpAlternate(void*) {
    using State = unsigned char();
    return CodeAt<State>(0x00404af0u)();
}
math::Calculation CatchUpScale(void*, bool positive, unsigned parameter) {
    const unsigned table = positive ? NFS_AT(data_008EB4D4) : NFS_AT(data_008EB4E8);
    using Value = math::Calculation NFS_THISCALL(void*, unsigned);
    return CodeAt<Value>(0x006533b0u)(reinterpret_cast<void*>(table), parameter);
}
}
struct AIPerpVehicle::HashPreparation {
    unsigned bit;
    unsigned destination;
    const char* text;
    volatile bool active;
};
void AIPerpVehicle::PrepareHash(void* payload) {
    auto& hash = *static_cast<HashPreparation*>(payload);
    auto& ready = Global<volatile unsigned>(NFS_AT(data_0090D990));
    ready = ready | hash.bit;
    hash.active = true;
    Global<volatile unsigned>(hash.destination) = str::Hash(hash.text);
    hash.active = false;
}
void AIPerpVehicle::UndoHashPreparation(void* payload) {
    auto& hash = *static_cast<HashPreparation*>(payload);
    if (hash.active) {
        hash.active = false;
        auto& ready = Global<volatile unsigned>(NFS_AT(data_0090D990));
        ready = ready & ~hash.bit;
    }
}
void AIPerpVehicle::PrepareZoneHashes() {
    if ((Global<volatile unsigned char>(NFS_AT(data_0090D990)) & 1) == 0) {
        HashPreparation hash{1, NFS_AT(data_0090D98C),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089167C)), false};
        platform::RunWithRuntimeCleanup(PrepareHash, UndoHashPreparation, &hash);
    }
    if ((Global<volatile unsigned char>(NFS_AT(data_0090D990)) & 2) == 0) {
        HashPreparation hash{2, NFS_AT(data_0090D988),
            reinterpret_cast<const char*>(NFS_AT(rdata_00891674)), false};
        platform::RunWithRuntimeCleanup(PrepareHash, UndoHashPreparation, &hash);
    }
}
struct AIPerpVehicle::Tick {
    volatile unsigned* elapsed;
    volatile unsigned* charge;
    void* target;
    const driver::VehicleTable* airCallbacks;
    float query[5];
    bool loud;
};
void AIPerpVehicle::ChargeCatchUp(Tick& tick, void* holder) {
    // Scratch14 first holds target speed, then the rounded charge.
    *tick.charge = driver::Cell<volatile unsigned>(tick.target, 0x18);
    unsigned pair[2] = {0, 0};
    using Gather = void*(void*, unsigned, void*, void*);
    void* const gathered = CodeAt<Gather>(0x004255a0u)(pair, 1, nullptr, nullptr);
    const long double average = FindAvgComplete_Result(gathered);
    const driver::CatchUpHolderTable* callbacks;
    float easing[3] = {0, 0, 0};
    // Native42957E..5AC: subtract before world/vptr reads, capture the
    // holder table before the rounded charge can alias that table word.
    asm volatile("fldt %[average]\n\tfsubs %[charge]\n\t"
                 "movl %[world], %%eax\n\tmovl (%[holder]), %%edx\n\t"
                 "fmuls 17540(%%eax)\n\tfmuls %[hundredth]\n\t"
                 "fstps %[charge]\n\tmovl %%edx, %[callbacks]"
                 : [charge] "+m"(*tick.charge), [callbacks] "=m"(callbacks)
                 : [average] "m"(average), [world] "m"(Global<void* volatile>(::nfs::race::PublishedRaceStatus::Address())),
                   [holder] "r"(holder), [hundredth] "m"(Global<const float>(NFS_AT(earlySharedFloat0p01)))
                 : "eax", "edx", "st", "memory");
    if (callbacks->easing(holder, easing) != 0) {
        const float result = driver::Round(((driver::Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) - easing[0]) *
            Constant(NFS_AT(earlySharedFloatHalf)) + Constant(NFS_AT(sharedUnitAndBaseInterface))) *
            driver::Float(ReadRaw(*tick.charge)));
        *tick.charge = driver::Bits(result);
    }
    using Charge = void NFS_THISCALL(void*, unsigned, unsigned, int, int);
    CodeAt<Charge>(0x00653e20u)(field_7b0, ReadRaw(*tick.charge),
        driver::Cell<volatile unsigned>(this, 0x7b4), 0, 0);
    auto& timer = driver::Cell<float>(this, 0x7b4);
    timer = driver::Round(driver::Wide(timer) - Constant(NFS_AT(sharedUnitAndBaseInterface)));
}
void AIPerpVehicle::WeighCatchUp(Tick& tick) {
    void* const vehicle = driver::VehicleAI(this);
    void* const state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    const int kind = driver::TableOf<driver::StateTable>(state).kind(state);
    const unsigned char held = kind == 2 ? 1 : 0;
    // SETE changes only the physical byte; high24 can still be untouched stack data.
    asm volatile("movb %[held], %[cell]" : [cell] "+m"(*tick.charge)
                 : [held] "q"(held) : "memory");
    auto* const status = static_cast<race::RaceStatus*>(
        Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
    const CatchUpWeightQueries queries{nullptr, CatchUpAlternate, CatchUpScale};
    ApplyCatchUp(race::BindCatchUpRuntime(*status),
        *static_cast<const race::CatchUpSpeed*>(tick.target),
        *static_cast<const race::CatchUpTuning*>(field_7b0), *tick.charge,
        driver::Cell<float>(this, 0x7b8), driver::Cell<float>(this, 0x7ac),
        driver::Cell<volatile unsigned>(this, 0x7a8), queries);
}
void AIPerpVehicle::UpdateSighting(Tick& tick) {
    void* const tracker = Tracker(this);
    const bool sighted = driver::TableOf<driver::TrackerTable>(tracker).sighted(tracker) != 0;
    auto* const nav = static_cast<world::WRoadNav*>(driver::Cell<void* volatile>(this, 0x70));
    nav->field_51 = sighted && Global<volatile unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
    const auto& callbacks = driver::TableOf<driver::TrackerTable>(tracker);
    asm volatile("" : : "r"(&callbacks) : "memory");
    driver::Cell<unsigned>(this, 0x7ac) = 0;
    driver::Cell<unsigned>(this, 0x7b8) = 0;
    asm volatile("" : : : "memory");
    bool chasing = false;
    if (callbacks.sighted(tracker) != 0) {
        void* const vehicle = driver::VehicleAI(this);
        void* const state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
        chasing = driver::TableOf<driver::StateTable>(state).stage(state) == 0;
    }
    tick.target = driver::TableOf<driver::TrackerTable>(tracker).target(tracker);
    if (!chasing || tick.target == nullptr) return;
    void* const referee = base.base.field_34;
    if (driver::TableOf<driver::RefereeTable>(referee).suspended(referee) != 0) return;
    void* holder = nullptr;
    if (Global<volatile unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u))) != 0) {
        holder = *Global<void** volatile>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
    }
    auto& timer = driver::Cell<float>(this, 0x7b4);
    unsigned char charge;
    asm volatile("flds %[elapsed]\n\tfadds %[timer]\n\tfsts %[timer]\n\t"
                 "fcomps %[one]\n\tfnstsw %%ax\n\ttestb $65, %%ah\n\tsete %[charge]"
                 : [timer] "+m"(timer), [charge] "=qm"(charge)
                 : [elapsed] "m"(*tick.elapsed), [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
                 : "eax", "st", "cc", "memory");
    if (charge != 0 && holder != nullptr) ChargeCatchUp(tick, holder);
    WeighCatchUp(tick);
}
void AIPerpVehicle::GatherGroundEvidence(Tick& tick) {
    void* const vehicle = driver::VehicleAI(this);
    void* const owner = driver::TableOf<driver::VehicleTable>(vehicle).owner(vehicle);
    void* const body = driver::TableOf<copcar::OwnerTable>(owner).body(owner);
    const float* const source = driver::TableOf<driver::BodyTable>(body).position(body);
    driver::CopyPoint(tick.query + 2, source);
    float ground[3];
    const float* const under = driver::TableOf<driver::BodyTable>(body).ground(body, ground);
    // Native query points into {Z,-X,X,height,Z}; callbacks can retain it.
    asm volatile("flds 12(%[query])\n\tfsubs 4(%[under])\n\t"
                 "movl 16(%[query]), %%eax\n\tmovl 76(%[self]), %%edx\n\t"
                 "movl %%eax, 0(%[query])\n\tfstps 12(%[query])\n\tflds 8(%[query])\n\t"
                 "movb $0, 1924(%[self])\n\tfchs\n\t"
                 "movb $0, 1925(%[self])\n\tfstps 4(%[query])\n\t"
                 "movl %%edx, %[callbacks]"
                 : "+m"(tick.query), "=m"(field_784), "=m"(field_785),
                   [callbacks] "=m"(tick.airCallbacks)
                 : [query] "r"(tick.query), [under] "r"(under), [self] "r"(this)
                 : "eax", "edx", "st", "memory");
}
void AIPerpVehicle::PostManagerNotice() {
    void* const chief = NFS_OBJ(copManagerPursuitFace);
    driver::TableOf<driver::ChiefTable>(chief).notice(chief, 0);
    unsigned holder;
    sweep06::UCrc32_UCrc32(&holder, reinterpret_cast<const char*>(NFS_AT(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name))));
    void* const tracker = Tracker(this);
    const int level = math::IntegerConversion::ToInt32(
        driver::TableOf<driver::TrackerTable>(tracker).heat(tracker));
    unsigned char message[0x14];
    void* const value = message::MForcePursuitStart_MForcePursuitStart(message, static_cast<unsigned>(level));
    using Dispatch = void NFS_THISCALL(void*, unsigned);
    CodeAt<Dispatch>(0x00654af0u)(value, holder);
}
void AIPerpVehicle::UpdateAirEvidence(Tick& tick) {
    tick.loud = true;
    void* const vehicle = driver::VehicleAI(this);
    void* const air = tick.airCallbacks->car(vehicle);
    if (air != nullptr) {
        if (driver::TableOf<driver::AirTable>(air).noise(air) < Constant(NFS_AT(earlySharedFloat0p05))) tick.loud = false;
        if (driver::TableOf<driver::AirTable>(air).canRequestSupport(air) != 0) {
            void* const rack = stl::SortedFindValue8(
                driver::Cell<void*>(base.base.field_34, 4), CodeAddress(0x00403f90u));
            if (rack != nullptr) {
                driver::TableOf<driver::AirControlsTable>(rack).control18(rack, 0);
                driver::TableOf<driver::AirControlsTable>(rack).control1c(rack, 0x3f800000);
                driver::TableOf<driver::AirControlsTable>(rack).control14(rack, 0);
                driver::TableOf<driver::AirControlsTable>(rack).control2c(rack, 0);
                driver::TableOf<driver::AirControlsTable>(rack).control24(rack, 0x3f800000);
                driver::TableOf<driver::AirControlsTable>(rack).control20(rack, 0);
            }
        }
        return;
    }
    auto& countdown = driver::Cell<unsigned>(this, 0x794);
    const unsigned next = countdown - 1;
    countdown = next;
    if ((next & 0x80000000u) == 0) return;
    countdown = 10;
    void* const chief = NFS_OBJ(copManagerPursuitFace);
    if (chief == nullptr || driver::TableOf<driver::ChiefTable>(chief).enabled(chief, 0) == 0) return;
    void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (world != nullptr && driver::Cell<unsigned>(world, 0x1960) != 0) return;
    if (world::TrackPathManager_FindZone(&::nfs::world::TrackPathManager::Get(), tick.query,
                                         14, nullptr) != nullptr) PostManagerNotice();
}
void AIPerpVehicle::UpdateZoneEvidence(Tick& tick) {
    unsigned seen = 0;
    void* record = world::TrackPathManager_FindZone(&::nfs::world::TrackPathManager::Get(), tick.query, 8, nullptr);
    while (record != nullptr) {
        const long double band = driver::Cell<float>(record, 0x14);
        bool near = band == Constant(NFS_AT(sharedFloatZero));
        if (!near) {
            long double gap = driver::Wide(*static_cast<const volatile float*>(tick.query + 3)) - band;
            if (gap < Constant(NFS_AT(sharedFloatZero))) gap = -gap;
            near = gap < Constant(NFS_AT(copManagerActivityLabel));
        }
        if (near) {
            if (field_790 == 0) {
                field_790 = 1;
                const unsigned limitWord = tick.loud ? 0x3d4ccccdu : 0x47c34f80u;
                __builtin_memcpy(&field_78c, &limitWord, sizeof limitWord);
            } else if (driver::Cell<volatile float>(this, 0x78c) > Constant(NFS_AT(sharedFloat999))) {
                driver::Cell<unsigned>(this, 0x788) = 0;
            } else {
                auto& timer = driver::Cell<float>(this, 0x788);
                asm volatile("flds %[elapsed]\n\tfadds %[timer]\n\tfstps %[timer]"
                    : [timer] "+m"(timer) : [elapsed] "m"(*tick.elapsed) : "st", "memory");
            }
            unsigned char over;
            // Reload both native DWORDs after the threshold store, then retain
            // the decision across the possibly aliasing incoming-cell clear.
            asm volatile("flds %[timer]\n\tfcomps %[limit]\n\tfnstsw %%ax\n\t"
                         "testb $65, %%ah\n\tsete %[over]"
                         : [over] "=qm"(over)
                         : [timer] "m"(driver::Cell<volatile float>(this, 0x788)),
                           [limit] "m"(driver::Cell<volatile float>(this, 0x78c))
                         : "eax", "st", "cc", "memory");
            // Native429942 writes the actual incoming argument cell on every kept zone.
            *tick.elapsed = 0;
            if (over) {
                const unsigned kind = driver::Cell<unsigned>(record, 0x30);
                if (kind == Global<volatile unsigned>(NFS_AT(data_0090D98C))) field_784 = 1;
                else {
                    field_785 = 1;
                    if (kind != Global<volatile unsigned>(NFS_AT(data_0090D988))) field_784 = 1;
                }
            }
            ++seen;
        }
        record = world::TrackPathManager_FindZone(&::nfs::world::TrackPathManager::Get(), tick.query, 8, record);
    }
    if (seen == 0) {
        field_790 = 0;
        driver::Cell<unsigned>(this, 0x788) = 0;
    }
}
void AIPerpVehicle::UpdateArgument(volatile unsigned& elapsed, volatile unsigned& chargeWord) {
    PrepareZoneHashes();
    unsigned snapshot;
    auto& timer = driver::Cell<float>(this, 0x7c0);
    asm volatile("flds %[timer]\n\tmovl %[elapsed], %[snapshot]\n\t"
                 "fsubs %[elapsed]\n\tfstps %[timer]"
                 : [timer] "+m"(timer), [snapshot] "=&r"(snapshot)
                 : [elapsed] "m"(elapsed) : "st", "memory");
    AIVehicle::Update(reinterpret_cast<AIVehicle*>(this), snapshot);
    Tick tick;
    tick.elapsed = &elapsed;
    tick.charge = &chargeWord;
    UpdateSighting(tick);
    GatherGroundEvidence(tick);
    UpdateAirEvidence(tick);
    UpdateZoneEvidence(tick);
}
__attribute__((naked)) void NFS_THISCALL AIPerpVehicle::Update(unsigned) {
    asm volatile("jmp %P0" : : "i"(&AIPerpVehicle_Update));
}
struct PerpVehicleEntry {
    __attribute__((noipa)) static void Run(AIPerpVehicle* self, volatile unsigned& elapsed,
                                          volatile unsigned& charge) {
        self->UpdateArgument(elapsed, charge);
    }
};
__attribute__((naked)) void NFS_THISCALL AIPerpVehicle_Update(void*, unsigned) {
    // Keep scratch14 at native aligned-frame−4C; it can be read before any charge.
    asm volatile("pushl %%ebp\n\tmovl %%esp, %%ebp\n\tandl $-16, %%esp\n\tsubl $96, %%esp\n\t"
                 "leal 20(%%esp), %%eax\n\tleal 8(%%ebp), %%edx\n\t"
                 "pushl %%eax\n\tpushl %%edx\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "movl %%ebp, %%esp\n\tpopl %%ebp\n\tret $4" : : "i"(&PerpVehicleEntry::Run));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x004293d0, nfs::ai::AIPerpVehicle_Update);
NFS_DIAGNOSTIC_CODE(0x004293d0, nfs::ai::AIPerpVehicle_Update);
