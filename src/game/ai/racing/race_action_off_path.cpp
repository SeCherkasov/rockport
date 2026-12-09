#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/racing/aiactionrace.h"
#include "game/world/roads/road_nav_with_cookies.h"
#include "game/math/legacy/table.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::ai {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
using Query = void* NFS_THISCALL(void*);
using Position = void NFS_THISCALL(void*, float*);
using Speed = long double NFS_THISCALL(void*);
using Tell = void NFS_THISCALL(void*, unsigned);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return Field<Fn*>(Field<void*>(object, 0), offset);
}
unsigned Narrow(long double value) {
    unsigned word;
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
    return word;
}
bool SaveReach(world::WRoadNav* nav, unsigned& word) {
    unsigned status;
    asm volatile("flds %[reach]\n\tfsts %[word]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : [word] "=m"(word), "=a"(status)
        : [reach] "m"(Field<float>(nav, 0x4c)),
          [limit] "m"(Global<float>(NFS_AT(earlySharedFloatTwo)))
        : "st", "cc", "memory");
    return (status & 0x4100u) == 0;
}
bool BelowReach(world::WRoadNav* nav, const unsigned& reach) {
    unsigned status;
    asm volatile("flds %[distance]\n\tfcomps %[reach]\n\tfnstsw %%ax"
        : "=a"(status)
        : [distance] "m"(Field<float>(nav, 0x4c)), [reach] "m"(reach)
        : "st", "cc", "memory");
    return (status & 0x0500u) == 0x0100u;
}
}  // namespace

struct AIActionRace::OffPathProbe {
    AIActionRace* action;
    world::WRoadNav* navigator;
    void* target;
    float position[3];
    unsigned speed;
    unsigned reach;
    unsigned pathType;
    world::WRoadNavWithCookies local;
    volatile int credit;
    bool offPath;
};

bool AIActionRace::ReadOffPath(OffPathProbe& probe) {
    void* const vehicle = Field<void*>(this, 0x40);
    probe.navigator = static_cast<world::WRoadNav*>(Slot<Query>(vehicle, 0x48)(vehicle));
    if (probe.navigator == nullptr) return false;
    void* const holder = Field<void*>(this, 0x30);
    probe.target = Slot<Query>(holder, 0x54)(holder);
    if (probe.target == nullptr) return false;
    void* const body = Field<void*>(this, 0x3c);
    Slot<Position>(body, 0xb8)(body, probe.position);
    probe.speed = Narrow(Slot<Speed>(probe.target, 0x2c)(probe.target));
    if (Field<unsigned char>(this, 0x64) != 0) return false;
    return SaveReach(probe.navigator, probe.reach);
}

void AIActionRace::ConfigureOffPath(OffPathProbe& probe) {
    auto& local = probe.local.nav;
    auto* const navigator = probe.navigator;
    Field<unsigned>(&local, 0x78) = 2;
    world::WRoadNav::SetPathPolicy(&local, probe.pathType);
    // Native reads the flag before laneType, then conditionally the global.
    const unsigned char filtered = Field<unsigned char>(navigator, 0x51);
    Field<unsigned>(&local, 0x80) = Field<unsigned>(navigator, 0x80);
    const unsigned filter = filtered != 0 && Global<unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1u : 0u;
    local.SetRaceFilter(static_cast<unsigned char>(filter));
    const unsigned char side = Field<unsigned char>(navigator, 0x52);
    const unsigned char flag = Field<unsigned char>(navigator, 0x54);
    Field<unsigned char>(&local, 0x52) = side;
    Field<unsigned char>(&local, 0x54) = flag;
    void* const road = Slot<Query>(probe.target, 0x20)(probe.target);
    world::WRoadNav::InitializeAtPoint(&local, reinterpret_cast<unsigned>(road),
        reinterpret_cast<unsigned>(probe.position), 0, 0x3f800000u);
}

bool AIActionRace::TestOffPathLocation(OffPathProbe& probe) {
    auto& local = probe.local.nav;
    if (Field<unsigned char>(&local, 0x50) == 0) return false;
    const int segment = Field<short>(&local, 0x8e);
    const auto* const segments = reinterpret_cast<const volatile unsigned char*>(::nfs::world::VolatileRoadNetwork().segments);
    const unsigned flagsAt = reinterpret_cast<unsigned>(segments) +
        static_cast<unsigned>(segment) * 0x16u + 0xau;
    if ((*reinterpret_cast<const volatile unsigned char*>(flagsAt) & 1u) != 0) return false;
    if (world::WRoadNav::IsSegmentInCookieTrail(probe.navigator, segment, 0) != 0) return false;
    if (probe.navigator->IsSegmentInPath(static_cast<unsigned>(segment))) return false;
    local.UpdateOccluded(0);
    return BelowReach(&local, probe.reach);
}

void AIActionRace::ProbeOffPath(void* payload) {
    auto& probe = *static_cast<OffPathProbe*>(payload);
    probe.local.Initialize();
    probe.pathType = Field<unsigned>(probe.navigator, 0x7c);
    // Native state0 owns only the completed local WRoadNavWithCookies.
    probe.credit = 0;
    probe.action->ConfigureOffPath(probe);
    probe.offPath = probe.action->TestOffPathLocation(probe);
}
void AIActionRace::ReleaseOffPath(void* payload) {
    auto& probe = *static_cast<OffPathProbe*>(payload);
    if (probe.credit == 0) {
        // Disarm before destruction, just like native normal/unwind action.
        probe.credit = -1;
        probe.local.Destroy();
    }
}

void AIActionRace::RecoverOffPath(OffPathProbe& probe) {
    void* const vehicle = Field<void*>(this, 0x40);
    Slot<Tell>(vehicle, 0x50)(vehicle, 2);
    unsigned speed = probe.speed;
    asm volatile("" : "+r"(speed) : : "memory");
    Field<unsigned>(probe.navigator, 0x78) = 2;
    const long double distance = math::TableGetValue_6533b0(
        reinterpret_cast<const void*>(NFS_AT(data_008EB434)), __builtin_bit_cast(float, speed));
    probe.speed = Narrow(distance);
    probe.navigator->Advance(probe.speed, probe.position, 0);
    probe.navigator->UpdateOccluded(1);
}

void AIActionRace::CheckOffPath() {
    OffPathProbe probe;
    probe.action = this;
    probe.credit = -1;
    probe.offPath = false;
    if (!ReadOffPath(probe)) return;
    platform::RunWithRuntimeCleanup(ProbeOffPath, ReleaseOffPath, &probe);
    ReleaseOffPath(&probe);
    if (probe.offPath) RecoverOffPath(probe);
}
bool AIActionRace::OnOffPathMessage(unsigned key) {
    if (Field<unsigned>(this, 0xac) != key) return false;
    CheckOffPath();
    return true;
}

void __attribute__((force_align_arg_pointer)) NFS_THISCALL CheckOffPathEntry(AIActionRace* self, unsigned) {
    self->CheckOffPath();
}
bool __attribute__((force_align_arg_pointer)) NFS_THISCALL OffPathMessageEntry(void* receiver, unsigned key, void*) {
    return reinterpret_cast<AIActionRace*>(static_cast<unsigned char*>(receiver) - 8)->OnOffPathMessage(key);
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00414780, nfs::ai::CheckOffPathEntry);
NFS_DIAGNOSTIC_CODE(0x00414780, nfs::ai::CheckOffPathEntry);
NFS_BIND_CODE(0x00422050, nfs::ai::OffPathMessageEntry);
NFS_DIAGNOSTIC_CODE(0x00422050, nfs::ai::OffPathMessageEntry);
