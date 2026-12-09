#if defined(__i386__)
#include "game/race/status/race_publication.h"
#include "game/sim/registered_interface.h"
#include "game/race/status/race_progress_thresholds.h"
#include "game/race/racers/racer_info.h"
#include "game/race/racers/racer_gameplay.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double LengthOf_410180(const float* v);
using LengthOf_410180Fn = long double(const float* v);
}  // namespace nfs::math

namespace nfs::math {
float LargerThenCapped(float left, float right, float cap);
using LargerThenCappedFn = float(float left, float right, float cap);
}  // namespace nfs::math


// Original entry: 0x005E92E0. Wide sums must remain live after their narrow
// stores: award thresholds and the progress fraction use the x87 value.
// Narrow() marks original single-precision stores. Ordered comparisons also
// retain their original NaN behavior.

namespace nfs::race {

void NFS_THISCALL RacerInfo::MarkChallengeComplete(RacerInfo* racer) {
    static_assert(offsetof(RacerInfo, unk_20) == 0x20);
    static_cast<volatile RacerInfo*>(racer)->unk_20 = 1;
}

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A real vtable: the table comes out of the object and the object goes in ecx.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Fn*>((*static_cast<void***>(object))[offset / 4u]);
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The virtual slots. Which of them is wide is decided by the instruction the
// original puts after the call, not by what the slot looks like: 0x24 lands in
// an `fmul` and 0x60 in an `fstp DWORD PTR`.
using GateFn = unsigned char NFS_THISCALL(void*);      // 0x20 and 0x40
using OwnerFn = void* NFS_THISCALL(void*);             // 0x20 of the racer
using ShareFn = long double NFS_THISCALL(void*);       // 0x24
using VelocityFn = void NFS_THISCALL(void*, float*);   // 0x68
using MeasureFn = float NFS_THISCALL(void*);           // 0x60

// 0x0040E4A0 and 0x0040E020: look one thing up for a racer and leave it in
// the caller's slot. thiscall, one word, `ret 0x4`, answer in al.
// The Engine and VehicleAI lookups belong to RegisteredInterface.
// Both preserve the complete output pointer and the byte reply.
using FetchFn = unsigned char NFS_THISCALL(void* self, void** out);

// 0x00410180: the length of a three-float vector. cdecl, one word, and it ends
// in a tail jump, so the `ret` is bare. Its answer goes straight into an
// `fmul` at the call site. Replaced by nfs::math::LengthOf_410180, hence
// CodeAt.
using LengthFn = long double(const float* vector);

// 0x00565F20: `add ecx,0x14C; call 0x005DDEC0; ret`. thiscall, nothing on the
// stack, and its answer is stored with `fstp DWORD PTR`. Not ours.
using AwardFn = float NFS_THISCALL(void* self);

// 0x005DC720: one element of the race's table at +0x443C, with a correction on
// the first element. thiscall, two words, `ret 0x8`; the answer meets an
// `fadd` and an `fsub`, so it is taken wide. Replaced by
// nfs::math::TableElementCorrected<0x443C, 0x448C, 0x4488>, hence CodeAt.
using TableFn = long double NFS_THISCALL(void* self, unsigned index,
                                         int enabled);

// 0x005DB420: one of the race's two spans, chosen by a word. thiscall, one
// word, `ret 0x4`; the answer meets an `fcom` and an `fdiv`, so it is wide
// here too. Replaced by nfs::race::PickScalar_5db420, hence CodeAt.
using SpanFn = long double NFS_THISCALL(void* self, unsigned second);

// 0x00402060: the larger of two, then capped by a third. cdecl, three words,
// bare `ret`; the answer meets an `fmul`. Replaced by
// nfs::math::LargerThenCapped, hence CodeAt.
using CapFn = float(float value, float low, float high);

// One threshold published the first time it is wanted, under its own bit.
long double Threshold(unsigned bit, unsigned cell, unsigned bits) {
    if ((Global<unsigned char>(NFS_AT(bss_0091E0B8)) & bit) == 0u) {
        NFS_OBJ(bss_0091E0B8) |= bit;
        // A word written and read back as a float is the pair strict aliasing
        // lets -O3 take apart, so the word goes through memcpy.
        ::nfs::StoreWordAt(cell, bits);
    }
    return Global<const float>(cell);
}

}  // namespace

namespace {
class LegacyProgressServices final : public RacerProgressServices {
public:
    bool ResolveVehicle(RacerInfo& info) override {
        vehicle_ = info.ResolveVehicle();
        if (vehicle_ == nullptr) return false;
        race_ = Global<void*>(PublishedRaceStatus::Address());
        return true;
    }
    bool EngineShare(math::Calculation& share) override {
        void* held = nullptr;
        if (::nfs::Named<FetchFn>(&sim::RegisteredInterface::FindNative<
                sim::RegisteredInterface::Kind::Engine>)(vehicle_, &held) == 0 ||
                Slot<GateFn>(held, 0x20)(held) == 0) return false;
        share = Slot<ShareFn>(held, 0x24)(held);
        return true;
    }
    bool OwnerActive() override {
        void* owner = Slot<OwnerFn>(vehicle_, 0x20)(vehicle_);
        return owner != nullptr && Slot<GateFn>(owner, 0x40)(owner) != 0;
    }
    void Velocity(float* velocity) override { Slot<VelocityFn>(vehicle_, 0x68)(vehicle_, velocity); }
    float AwardTime(RacerInfo& racer) override { return CodeAt<AwardFn>(0x00565f20u)(&racer); }
    float ProgressCap() override { return At<float>(race_, 0x4484); }
    float FirstLapLength() override { return At<float>(race_, 0x4488); }
    float LaterLapLength() override { return At<float>(race_, 0x448c); }
    float Measure() override {
        void* held = nullptr;
        if (::nfs::Named<FetchFn>(&sim::RegisteredInterface::FindNative<
                sim::RegisteredInterface::Kind::VehicleAI>)(vehicle_, &held) == 0) return 0.0f;
        return Slot<MeasureFn>(held, 0x60)(held);
    }
    math::Calculation SectionLength(unsigned section, int lap) override {
        return CodeAt<TableFn>(0x005dc720u)(race_, section, lap);
    }
    math::Calculation LapSpan(unsigned lap) override {
        return CodeAt<SpanFn>(0x005db420u)(race_, lap);
    }
    float DistanceThreshold() override { return Threshold(1u, NFS_AT(bss_0091E0B4), 0x43c92ae1u); }
    float SpeedThreshold() override { return Threshold(2u, NFS_AT(bss_0091E0B0), 0x41d6930cu); }
private:
    void* vehicle_{};
    void* race_{};
};
}
void RacerInfo::UpdateProgress(float step) {
    LegacyProgressServices services;
    UpdateRacerProgress(*this, step, services);
}

}  // namespace nfs::race


NFS_BIND_CODE(0x005dc6a0, nfs::race::RacerInfo::MarkChallengeComplete);
NFS_DIAGNOSTIC_CODE(0x005dc6a0, nfs::race::RacerInfo::MarkChallengeComplete);

#endif
