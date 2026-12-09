#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/sim/clock.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
void* NFS_THISCALL Post_654af0(void*, unsigned);
void* NFS_THISCALL MNotifyRaceTime__Construct(void*, unsigned, unsigned char, unsigned);
void* NFS_THISCALL InitId_5dba10(void*, unsigned);
void* NFS_THISCALL InitId_5dbaf0(void*);
void* NFS_THISCALL InitId_5dbbc0(void*);
}
namespace nfs::race {
namespace {
using Float = float __attribute__((may_alias));
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
void RefreshPending(attrib::GameplayVault* item) {
    if (item != nullptr && static_cast<volatile attrib::GameplayVault*>(item)->image == nullptr)
        attrib::GameplayManager::Current()->LoadVault(item);
}
}

bool RaceStatus::FrameTimeLimitEnabled() {
    auto* const parameter = static_cast<RaceParameters*>(static_cast<volatile RaceStatus*>(this)->parameters);
    if (parameter == nullptr) return false;
    auto& held = *static_cast<volatile RaceParameters*>(parameter);
    RefreshPending(held.firstPending);
    RefreshPending(held.secondPending);
    void* const attributes = held.attributes;
    const void* value = attrib::GetValuePtr(attributes, 0x7585f041, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    const float limit = *static_cast<const volatile float*>(value);
    return limit > Constant(NFS_AT(sharedFloatZero));
}

void RaceStatus::CaptureFrameElapsed(volatile unsigned& scratch) {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    if (fields.parameters == nullptr) scratch = 0;
    else {
        const long double elapsed = masterTimer.Elapsed();
        *reinterpret_cast<volatile Float*>(&scratch) = static_cast<float>(elapsed);
    }
}

struct RaceStatus::FrameNotification {
    RaceStatus* owner;
    volatile unsigned* scratch;
    void* (*construct)(FrameNotification*);
    unsigned words[7];
};

// The published address is the physical channel word consumed by Post's RET4.
// The incoming scratch can expose that word to the intervening callbacks.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void RaceStatus::PostFrameNotification(FrameNotification& notice) {
    static_assert(offsetof(FrameNotification, scratch) == 4);
    static_assert(offsetof(FrameNotification, construct) == 8);
    volatile unsigned frameAnchor = 0;
    asm volatile(
        "push $0x20d60dbf\n\t"
        "mov %%esp,%%eax\n\t"
        "mov 4(%%esi),%%edx\n\t"
        "mov %%eax,(%%edx)\n\t"
        "push %%esi\n\t"
        "call *8(%%esi)\n\t"
        "add $4,%%esp\n\t"
        "mov %%eax,%%ecx\n\t"
        "call %P[post]"
        :: "S"(&notice), "m"(frameAnchor), [post] "i"(&message::Post_654af0)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void* RaceStatus::ConstructFrameTime(FrameNotification* notice) {
    RaceStatus* const owner = notice->owner;
    const unsigned char enabled = owner->FrameTimeLimitEnabled() ? 1 : 0;
    owner->CaptureFrameElapsed(*notice->scratch);
    const long double remaining = owner->RemainingTime();
    // Native reads the held elapsed word before rounding the remaining value.
    const unsigned elapsedBits = *notice->scratch;
    volatile float narrowed = static_cast<float>(remaining);
    const unsigned remainingBits = __builtin_bit_cast(unsigned, static_cast<float>(narrowed));
    return message::MNotifyRaceTime__Construct(notice->words, elapsedBits, enabled, remainingBits);
}
void* RaceStatus::ConstructExpiredTime(FrameNotification* notice) {
    return message::InitId_5dbaf0(notice->words);
}
void* RaceStatus::ConstructLoadingComplete(FrameNotification* notice) {
    return message::InitId_5dbbc0(notice->words);
}
void RaceStatus::PostFrameTime(volatile unsigned& scratch) {
    FrameNotification notice;
    notice.owner = this;
    notice.scratch = &scratch;
    notice.construct = &ConstructFrameTime;
    PostFrameNotification(notice);
}
void RaceStatus::PostExpiredTime(volatile unsigned& scratch) {
    FrameNotification notice;
    notice.owner = this;
    notice.scratch = &scratch;
    notice.construct = &ConstructExpiredTime;
    PostFrameNotification(notice);
}
void RaceStatus::PostLoadingComplete(volatile unsigned& scratch) {
    FrameNotification notice;
    notice.owner = this;
    notice.scratch = &scratch;
    notice.construct = &ConstructLoadingComplete;
    PostFrameNotification(notice);
}

void RaceStatus::NotifyElapsedSecond(volatile unsigned& scratch) {
    CaptureFrameElapsed(scratch);
    const int second = math::IntegerConversion::ToInt32FromFloatBits(scratch);
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    if (second <= fields.lastNotifiedSecond) return;
    const unsigned elapsedBits = scratch;
    fields.lastNotifiedSecond = second;
    unsigned tick[5];
    message::Post_654af0(message::InitId_5dba10(tick, elapsedBits), 0x20d60dbf);
}

void RaceStatus::SynchronizeFrameClock() {
    auto* const status = *reinterpret_cast<RaceStatus* const volatile*>(::nfs::race::PublishedRaceStatus::Address());
    if (status == nullptr) return;
    auto* const parameter = static_cast<RaceParameters*>(static_cast<volatile RaceStatus*>(status)->parameters);
    if (parameter == nullptr || parameter->RaceType() != 8) return;
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    const unsigned char paused = fields.timerPauseRequested;
    const unsigned char running = fields.masterTimer.running;
    if (paused == 1) {
        if (running == 0) return;
        const long double now = sim::SimulationClock::ElapsedSeconds();
        long double delta;
        // Native publishes running=0 between FSUB and the fresh accumulated FADD.
        asm volatile("fsubs %2" : "=t"(delta)
            : "0"(now), "m"(fields.masterTimer.startedAt) : "memory");
        fields.masterTimer.running = 0;
        fields.masterTimer.accumulated = static_cast<float>(delta + fields.masterTimer.accumulated);
    } else if (running == 0) {
        const long double elapsed = masterTimer.Elapsed();
        fields.masterTimer.accumulated = static_cast<float>(elapsed);
        fields.masterTimer.startedAt = sim::SimulationClock::ElapsedSeconds();
        fields.masterTimer.running = 1;
    }
}
} // namespace nfs::race
