#include "game/race/icons/world_icon_assets.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/lua/bindings/racer_rewards.h"
#include "game/sim/interface_registry.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::attrib { int Game_GetRacerIndex(unsigned); }
namespace nfs::race { void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned); }
namespace nfs::frontend {
void* NFS_THISCALL FindRecord_56ecc0(void*, unsigned);
void* NFS_THISCALL RecordAt_56f120(void*, unsigned char);
void* NFS_THISCALL Dispatch_4ae8f0(void*, int);
}
namespace nfs::math {
void NFS_THISCALL ArmDefaultTimedEvent(void*, float);
}
namespace nfs::message {
template<unsigned Kind> void* NFS_THISCALL MakeMessage(void*, unsigned, unsigned);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}

namespace nfs::lua {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Method(void* object, unsigned slot) {
    return Field<Fn*>(Field<void*>(object, 0), slot);
}
using Object = void* NFS_THISCALL(void*);
using IsPlayer = unsigned char NFS_THISCALL(void*);
using Index = int NFS_THISCALL(void*);

struct __attribute__((may_alias)) CarSlot {
    unsigned char unknown[0x11];
    volatile unsigned char careerRecord;
};
struct __attribute__((may_alias)) CareerRecord {
    unsigned char unknown[0x10];
    volatile unsigned bounty;
};
static_assert(offsetof(CarSlot, careerRecord) == 0x11);
static_assert(offsetof(CareerRecord, bounty) == 0x10);

unsigned BankAddress(void* profile) {
    return reinterpret_cast<unsigned>(profile) + 0x414u;
}
} // namespace

void* RacerRewards::FirstPlayerSimable() {
    constexpr unsigned countOffset = ::nfs::sim::kWorldPlayerCountOffset;
    constexpr unsigned arrayOffset = ::nfs::sim::kWorldPlayerWordsOffset;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(countOffset)) == 0) return nullptr;
    void* const array = Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(arrayOffset));
    void* const player = Field<void*>(array, 0);
    if (player == nullptr) return nullptr;
    void* const simable = Method<Object>(player, 4)(player);
    if (simable == nullptr || Method<IsPlayer>(simable, 0x24)(simable) == 0) return nullptr;
    return simable;
}

int RacerRewards::PlayerIndex(void* simable) {
    void* const owner = Method<Object>(simable, 0x20)(simable);
    return Method<Index>(owner, 0x1c)(owner);
}

void* RacerRewards::ProfileAt(int index) {
    void* const profiles = Global<void*>(NFS_AT(bss_0091CF90));
    return Field<void*>(profiles, 0x10u + static_cast<unsigned>(index) * 4u);
}

void RacerRewards::AwardPointsIncoming(const volatile unsigned* arguments) {
    void* const racer = reinterpret_cast<void*>(arguments[0]);
    const unsigned index = static_cast<unsigned>(attrib::Game_GetRacerIndex(reinterpret_cast<unsigned>(racer))) - 1u;
    void* const info = race::RecordAt_5dbed0(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), index);
    // The provider consumes one raw F32 word. Avoid a caller-side x87 load
    // and preserve the late read of the original second formal.
    const unsigned points = arguments[1];
    AccumulatePoints(info, points);
    PulsePlayerReward(racer);
}

void RacerRewards::PulsePlayerReward(void* racer) {
    void* const owner = Method<Object>(racer, 0x20)(racer);
    if (owner == nullptr) return;
    void* const inner = Method<Object>(owner, 0x20)(owner);
    auto* const interfaces = static_cast<sim::InterfaceRegistry*>(Field<void*>(inner, 4));
    if (interfaces->Find(CodeAddress(0x005650b0u)) == nullptr) return;
    void* const treatment = render::VisualTreatment::Acquire();
    if (treatment != nullptr) math::ArmDefaultTimedEvent(treatment, 0.2f);
    frontend::Dispatch_4ae8f0(Global<void*>(NFS_AT(bss_00911FA8)), 4);
}

void RacerRewards::AwardBountyIncoming(const volatile unsigned* amount) {
    void* const simable = FirstPlayerSimable();
    if (simable == nullptr) return;
    const int index = PlayerIndex(simable);
    // Award performs this table read even for an out-of-range index;
    // the getter validates first. Keep those two native paths distinct.
    void* const profile = ProfileAt(index);
    if (index < 0 || index >= 2) return;
    void* const bank = ::nfs::Opaque(reinterpret_cast<void*>(BankAddress(profile)));
    if (bank == nullptr) return;
    auto* const car = static_cast<CarSlot*>(frontend::FindRecord_56ecc0(bank, Field<unsigned>(profile, 0xa8)));
    if (car == nullptr) return;
    auto* const career = static_cast<CareerRecord*>(frontend::RecordAt_56f120(bank, car->careerRecord));
    if (career == nullptr) return;
    const unsigned total = career->bounty + *amount;
    const unsigned* const divisor = race::IconAssets().bountyDivisor;
    career->bounty = total / *reinterpret_cast<const volatile unsigned*>(divisor);
    PublishBounty(simable, bank);
}

void RacerRewards::PublishBounty(void* simable, void* bank) {
    const unsigned handle = Field<unsigned>(simable, 8);
    const unsigned total = static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(bank)));
    unsigned message[6];
    void* const built = message::MakeMessage<0x004058e0u>(message, handle, total);
    message::Post_654af0(built, 0x20d60dbfu);
}

unsigned RacerRewards::PlayerBounty() {
    void* const simable = FirstPlayerSimable();
    if (simable == nullptr) return 0;
    const int index = PlayerIndex(simable);
    if (index < 0 || index >= 2) return 0;
    const unsigned bank = BankAddress(ProfileAt(index));
    if (bank == 0) return 0;
    return static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(reinterpret_cast<void*>(bank))));
}

} // namespace nfs::lua
